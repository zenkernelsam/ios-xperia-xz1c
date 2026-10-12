//! Transitional phase driver for plans containing an opaque DNS transport.
//!
//! PacketTunnel writeDNSQuery:0x1000e36e0 and writeTo:0x1000d9be4 enqueue all
//! eligible writes before receiving. TLS/proxy/QUIC/DNSCrypt still use their
//! existing drivers until those drivers expose equivalent nonblocking state.

use super::native_tcp::{wait_ms, TcpChannel};
use super::{dns, udp_dial, DnsServer, Pooled, Resolver, RETRY_TICK};
use crate::poller::{self, PollFd, POLLIN, POLLOUT};
use std::io;
use std::net::{SocketAddr, UdpSocket};
use std::sync::Arc;
use std::time::{Duration, Instant};

pub(super) struct Request<'a> {
    pub server: &'a DnsServer,
    pub qtype: u16,
    pub wire: Arc<[u8]>,
}

enum Stage {
    Datagram {
        write: bool,
        remaining: u32,
        next: Instant,
    },
    Stream {
        until: Instant,
    },
    Done,
}

struct Slot {
    channel: usize,
    qtype: u16,
    wire: Arc<[u8]>,
    stage: Stage,
    sent: bool,
}

impl Slot {
    fn id(&self) -> u16 {
        u16::from_be_bytes([self.wire[0], self.wire[1]])
    }

    fn live(&self) -> bool {
        !matches!(self.stage, Stage::Done)
    }
}

struct Channel<'a> {
    server: &'a DnsServer,
    key: String,
    pooled: Option<Pooled>,
    relay: bool,
    udp_redialed: bool,
    tcp_redialed: bool,
}

impl Channel<'_> {
    fn address(&self) -> SocketAddr {
        SocketAddr::new(
            self.server.host.parse().expect("native literal"),
            self.server.port,
        )
    }

    fn packets(&mut self) -> Option<&mut Pooled> {
        self.pooled.as_mut().filter(|p| p.is_packet_channel())
    }

    fn is_relay(&self) -> bool {
        self.relay
    }

    fn tcp(&mut self) -> Option<&mut TcpChannel> {
        match self.pooled.as_mut()? {
            Pooled::Tcp(tcp) => Some(tcp),
            Pooled::Udp { fallback, .. } => fallback.as_mut(),
            _ => None,
        }
    }

    fn replace_tcp(&mut self) -> io::Result<()> {
        let tcp = TcpChannel::connect(self.address())?;
        match self.pooled.as_mut() {
            Some(Pooled::Udp { fallback, .. }) => *fallback = Some(tcp),
            _ => self.pooled = Some(Pooled::Tcp(tcp)),
        }
        Ok(())
    }
}

struct Batch<'a> {
    channels: Vec<Channel<'a>>,
    slots: Vec<Slot>,
    interval: Duration,
    timeout: Duration,
    last_error: String,
}

impl Resolver {
    pub(super) fn exchange_native_compat<T>(
        &mut self,
        requests: &[Request<'_>],
        retries: u32,
        deadline: &mut Instant,
        mut accept: impl FnMut(
            &mut Resolver,
            &DnsServer,
            u16,
            Vec<u8>,
            usize,
        ) -> Result<Option<T>, String>,
    ) -> Result<(Option<T>, String), String> {
        let mut batch = Batch {
            channels: Vec::new(),
            slots: Vec::with_capacity(requests.len()),
            interval: self.timeout.min(RETRY_TICK),
            timeout: self.timeout,
            last_error: String::new(),
        };
        let cancel = self.active_cancel.clone();
        let stopped = || cancel.as_ref().is_some_and(|c| c.stopped());
        if stopped() {
            return Err("DNS query cancelled".into());
        }
        if requests.is_empty() {
            return Ok((None, String::new()));
        }
        for request in requests {
            let channel = match batch
                .channels
                .iter()
                .position(|c| c.key == request.server.address())
            {
                Some(channel) => channel,
                None => {
                    let server = request.server;
                    let key = server.address().to_string();
                    let pooled = self.take_query_socket(server);
                    let pooled = pooled
                        .and_then(|pooled| {
                            match &pooled {
                                Pooled::Udp { sock, .. } | Pooled::Mdns(sock) => {
                                    sock.set_nonblocking(true)?
                                }
                                Pooled::Tcp(_) => {}
                                Pooled::Relay(_) => {}
                                _ => return Err(io::Error::other("unexpected native DNS socket")),
                            }
                            Ok(pooled)
                        })
                        .map_err(|e| batch.last_error = e.to_string())
                        .ok();
                    batch.channels.push(Channel {
                        server,
                        key,
                        relay: pooled.as_ref().is_some_and(Pooled::is_relay),
                        pooled,
                        udp_redialed: false,
                        tcp_redialed: false,
                    });
                    batch.channels.len() - 1
                }
            };
            // Retain the prior per-phase logical-answer accounting until
            // this plan's opaque transport can join the query-clock driver.
            if batch
                .slots
                .iter()
                .any(|s| s.channel == channel && s.wire[..2] == request.wire[..2])
            {
                continue;
            }
            let wire = request
                .server
                .ecs_apply(&request.wire)
                .map(Arc::from)
                .unwrap_or_else(|| Arc::clone(&request.wire));
            let index = batch.slots.len();
            batch.slots.push(Slot {
                channel,
                qtype: request.qtype,
                wire,
                stage: Stage::Done,
                sent: false,
            });
            match batch.channels[channel].pooled {
                Some(Pooled::Tcp(_)) => batch.start_stream(index, deadline, false),
                Some(Pooled::Udp { .. }) | Some(Pooled::Mdns(_)) | Some(Pooled::Relay(_)) => {
                    batch.slots[index].stage = Stage::Datagram {
                        write: true,
                        remaining: if request.server.is_mdns || batch.channels[channel].is_relay() {
                            0
                        } else {
                            retries
                        },
                        next: (*deadline).min(
                            Instant::now()
                                + if request.server.is_mdns || batch.channels[channel].is_relay() {
                                    batch.timeout
                                } else {
                                    batch.interval
                                },
                        ),
                    };
                }
                _ => {}
            }
        }

        let mut buf = std::mem::take(&mut self.native_receive);
        let mut fds = std::mem::take(&mut self.native_poll);
        let result = (|| {
            let mut sources = Vec::with_capacity(batch.channels.len() * 2);
            loop {
                if stopped() {
                    return Err("DNS query cancelled".into());
                }
                // All initial writes (AAAA then A within each socket) are
                // submitted before any response can complete the batch.
                batch.write_datagrams(self, deadline);
                for channel in 0..batch.channels.len() {
                    if let Some(tcp) = batch.channels[channel].tcp() {
                        if let Err(error) = tcp.flush(false) {
                            batch.stream_error(channel, error, deadline);
                        }
                    }
                }
                for channel in 0..batch.channels.len() {
                    for stream in [false, true] {
                        // Bound the drain so stray datagrams cannot starve
                        // another upstream, cancellation, or the retry timer.
                        for _ in 0..32 {
                            if stopped() {
                                return Err("DNS query cancelled".into());
                            }
                            if !batch.live_on(channel, stream) {
                                break;
                            }
                            let received = if stream {
                                match batch.channels[channel].tcp() {
                                    Some(tcp) => tcp.read(),
                                    None => break,
                                }
                            } else {
                                match batch.channels[channel].packets() {
                                    Some(socket) => {
                                        if buf.is_empty() {
                                            buf.resize(65535, 0);
                                        }
                                        socket
                                            .recv_packet(&mut buf)
                                            .map(|n| Some(buf[..n].to_vec()))
                                    }
                                    None => break,
                                }
                            };
                            let answer = match received {
                                Ok(Some(answer)) => answer,
                                Ok(None) => break,
                                Err(e) if e.kind() == io::ErrorKind::WouldBlock => break,
                                Err(e) if e.kind() == io::ErrorKind::Interrupted => continue,
                                Err(error) => {
                                    if stream {
                                        batch.stream_error(channel, error, deadline);
                                    } else {
                                        batch.datagram_error(self, channel, error, deadline);
                                    }
                                    break;
                                }
                            };
                            let Some(index) = batch.match_reply(channel, stream, &answer) else {
                                continue;
                            };
                            if let Stage::Stream { until } = batch.slots[index].stage {
                                if Instant::now() >= until {
                                    batch.slots[index].stage = Stage::Done;
                                    batch.last_error = "DNS stream timed out".into();
                                    continue;
                                }
                            } else if Instant::now() >= *deadline {
                                batch.expire(deadline);
                                continue;
                            }
                            if !stream
                                && answer[2] & 0x02 != 0
                                && !batch.channels[channel].server.is_mdns
                                && !batch.channels[channel].is_relay()
                            {
                                batch.start_stream(index, deadline, true);
                                continue;
                            }
                            batch.slots[index].stage = Stage::Done;
                            let count = batch.slots.iter().filter(|s| s.live()).count();
                            if stopped() {
                                return Err("DNS query cancelled".into());
                            }
                            match accept(
                                self,
                                batch.channels[channel].server,
                                batch.slots[index].qtype,
                                answer,
                                count,
                            ) {
                                Ok(Some(result)) => return Ok(Some(result)),
                                Ok(None) => {}
                                Err(error) => {
                                    batch.last_error = error;
                                    if !stream
                                        && !batch.channels[channel].server.is_mdns
                                        && !batch.channels[channel].is_relay()
                                    {
                                        batch.start_stream(index, deadline, true);
                                    }
                                }
                            }
                        }
                    }
                }
                batch.expire(deadline);
                batch.write_datagrams(self, deadline);
                if !batch.slots.iter().any(Slot::live) {
                    return Ok(None);
                }
                fds.clear();
                sources.clear();
                let mut next = *deadline;
                for slot in &batch.slots {
                    match slot.stage {
                        Stage::Datagram { next: due, .. } => {
                            next = next.min(due);
                        }
                        Stage::Stream { until } => next = next.min(until),
                        Stage::Done => {}
                    }
                }
                for channel in 0..batch.channels.len() {
                    if batch.live_on(channel, false) {
                        let writing = batch.slots.iter().any(|s| {
                            s.channel == channel
                                && matches!(s.stage, Stage::Datagram { write: true, .. })
                        });
                        if let Some(socket) = batch.channels[channel].packets() {
                            socket.packet_poll_set(&mut fds, writing);
                            sources.resize(fds.len(), (channel, false));
                        }
                    }
                    if batch.live_on(channel, true) {
                        if let Some(tcp) = batch.channels[channel].tcp() {
                            fds.push(PollFd::new(
                                tcp.socket(),
                                POLLIN | if tcp.wants_write() { POLLOUT } else { 0 },
                            ));
                            sources.push((channel, true));
                        }
                    }
                }
                if let Some(cancel) = &cancel {
                    fds.push(PollFd::new(cancel.socket(), POLLIN));
                }
                if stopped() {
                    return Err("DNS query cancelled".into());
                }
                poller::poll(&mut fds, wait_ms(next)).map_err(|e| e.to_string())?;
                if stopped() {
                    return Err("DNS query cancelled".into());
                }
                for (fd, &(channel, stream)) in fds.iter().zip(&sources) {
                    if fd.revents == 0 {
                        continue;
                    }
                    if stream {
                        if let Some(tcp) = batch.channels[channel].tcp() {
                            if let Err(error) = tcp.flush(true) {
                                batch.stream_error(channel, error, deadline);
                            }
                        }
                    } else if let Some(socket) = batch.channels[channel].packets() {
                        if let Err(error) = socket.packet_on_ready(fd) {
                            batch.datagram_error(self, channel, error, deadline);
                        }
                    }
                }
            }
        })();
        // Return channel ownership on every ordinary completion/error. No
        // pending callback survives this point, so late replies cannot cache.
        for channel in &mut batch.channels {
            let keep = match channel.pooled.as_mut() {
                Some(Pooled::Tcp(tcp)) => tcp.cancel_writes(),
                Some(Pooled::Udp { sock, fallback }) => {
                    if fallback.as_mut().is_some_and(|tcp| !tcp.cancel_writes()) {
                        fallback.take();
                    }
                    sock.set_nonblocking(false).is_ok()
                }
                Some(Pooled::Mdns(sock)) => sock.set_nonblocking(false).is_ok(),
                Some(Pooled::Relay(channel)) => !channel.wants_write(),
                _ => false,
            };
            if keep {
                self.sockets.insert(
                    std::mem::take(&mut channel.key),
                    channel.pooled.take().unwrap(),
                );
            }
        }
        self.native_receive = buf;
        self.native_poll = fds;
        result.map(|result| (result, batch.last_error))
    }
}

impl Batch<'_> {
    fn live_on(&self, channel: usize, stream: bool) -> bool {
        self.slots.iter().any(|s| {
            s.channel == channel
                && match s.stage {
                    Stage::Stream { .. } => stream,
                    Stage::Datagram { .. } => !stream,
                    Stage::Done => false,
                }
        })
    }

    fn start_stream(&mut self, index: usize, deadline: &mut Instant, fallback: bool) {
        let channel = self.slots[index].channel;
        let now = Instant::now();
        if fallback {
            *deadline = (*deadline).max(now + Duration::from_secs(2));
        }
        let result = (|| {
            if self.channels[channel].tcp().is_none() {
                self.channels[channel].replace_tcp()?;
            }
            self.channels[channel]
                .tcp()
                .unwrap()
                .queue(Arc::clone(&self.slots[index].wire))
        })();
        match result {
            Ok(()) => {
                self.slots[index].stage = Stage::Stream {
                    until: (*deadline).min(now + self.timeout),
                };
                self.slots[index].sent = true;
            }
            Err(error) => {
                self.slots[index].stage = Stage::Done;
                self.last_error = error.to_string();
            }
        }
    }

    fn write_datagrams(&mut self, owner: &mut Resolver, deadline: &mut Instant) {
        for index in 0..self.slots.len() {
            if !matches!(self.slots[index].stage, Stage::Datagram { write: true, .. }) {
                continue;
            }
            let channel = self.slots[index].channel;
            let server = self.channels[channel].server;
            let Some(socket) = self.channels[channel].packets() else {
                continue;
            };
            let result = socket.send_packet(server, &self.slots[index].wire);
            match result {
                Ok(()) => {
                    let interval = if self.channels[channel].server.is_mdns
                        || self.channels[channel].is_relay()
                    {
                        self.timeout
                    } else {
                        self.interval
                    };
                    if let Stage::Datagram { write, next, .. } = &mut self.slots[index].stage {
                        *write = false;
                        *next = (*deadline).min(Instant::now() + interval);
                    }
                    self.slots[index].sent = true;
                }
                Err(e)
                    if matches!(
                        e.kind(),
                        io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                    ) => {}
                Err(error) => self.datagram_error(owner, channel, error, deadline),
            }
        }
    }

    fn match_reply(&self, channel: usize, stream: bool, answer: &[u8]) -> Option<usize> {
        if answer.len() < 12 || answer[2] & 0x80 == 0 {
            return None;
        }
        let id = u16::from_be_bytes([answer[0], answer[1]]);
        self.slots.iter().position(|slot| {
            if slot.channel != channel || !slot.sent || slot.id() != id {
                return false;
            }
            let pending = match slot.stage {
                Stage::Datagram { .. } => !stream,
                Stage::Stream { .. } => stream,
                Stage::Done => false,
            };
            pending && question_matches(&slot.wire, answer, self.channels[channel].server.is_mdns)
        })
    }

    fn expire(&mut self, deadline: &mut Instant) {
        let now = Instant::now();
        for index in 0..self.slots.len() {
            let channel = self.slots[index].channel;
            match &mut self.slots[index].stage {
                Stage::Datagram {
                    write,
                    remaining,
                    next,
                } if now >= *next || now >= *deadline => {
                    if *remaining > 0 && now < *deadline {
                        *remaining -= 1;
                        *write = true;
                        *next = (*deadline).min(now + self.interval);
                    } else if self.channels[channel].server.is_mdns
                        || self.channels[channel].is_relay()
                    {
                        self.slots[index].stage = Stage::Done;
                        self.last_error = "DNS packet query timed out".into();
                    } else {
                        self.start_stream(index, deadline, true);
                    }
                }
                Stage::Stream { until } if now >= *until => {
                    self.slots[index].stage = Stage::Done;
                    self.last_error = "DNS stream timed out".into();
                }
                _ => {}
            }
        }
    }

    fn stream_error(&mut self, channel: usize, error: io::Error, deadline: &mut Instant) {
        self.last_error = error.to_string();
        let retry = !self.channels[channel].tcp_redialed;
        self.channels[channel].tcp_redialed = true;
        match self.channels[channel].pooled.as_mut() {
            Some(Pooled::Udp { fallback, .. }) => {
                fallback.take();
            }
            _ => {
                self.channels[channel].pooled.take();
            }
        }
        let until = self
            .slots
            .iter()
            .filter(|s| s.channel == channel)
            .filter_map(|s| {
                if let Stage::Stream { until } = s.stage {
                    Some(until)
                } else {
                    None
                }
            })
            .min();
        let retry = retry
            && until.is_some_and(|until| Instant::now() < until)
            && self.channels[channel].replace_tcp().is_ok();
        for slot in &mut self.slots {
            if slot.channel != channel || !matches!(slot.stage, Stage::Stream { .. }) {
                continue;
            }
            if !retry
                || self.channels[channel]
                    .tcp()
                    .unwrap()
                    .queue(Arc::clone(&slot.wire))
                    .is_err()
            {
                slot.stage = Stage::Done;
            }
        }
        let _ = deadline; // Re-dial preserves the original stream deadline.
    }

    fn datagram_error(
        &mut self,
        owner: &mut Resolver,
        channel: usize,
        error: io::Error,
        deadline: &mut Instant,
    ) {
        self.last_error = error.to_string();
        let retry = !self.channels[channel].is_relay() && !self.channels[channel].udp_redialed;
        self.channels[channel].udp_redialed = true;
        if retry {
            if let Ok(mut replacement) = owner.dial_query_socket(self.channels[channel].server) {
                if let (Pooled::Udp { fallback: new, .. }, Some(Pooled::Udp { fallback, .. })) =
                    (&mut replacement, &mut self.channels[channel].pooled)
                {
                    *new = fallback.take();
                }
                self.channels[channel].pooled = Some(replacement);
                for slot in &mut self.slots {
                    if slot.channel == channel {
                        if let Stage::Datagram { write, .. } = &mut slot.stage {
                            *write = true;
                        }
                    }
                }
                return;
            }
        }
        for index in 0..self.slots.len() {
            if self.slots[index].channel == channel
                && matches!(self.slots[index].stage, Stage::Datagram { .. })
            {
                if self.channels[channel].server.is_mdns || self.channels[channel].is_relay() {
                    self.slots[index].stage = Stage::Done;
                } else {
                    self.start_stream(index, deadline, true);
                }
            }
        }
        if self.channels[channel].is_relay() {
            self.channels[channel].pooled.take();
        }
    }
}

pub(super) fn question_matches(query: &[u8], answer: &[u8], mdns: bool) -> bool {
    // An error response may omit the question, but cannot carry cache data.
    if answer[4..6] == [0, 0] {
        if mdns {
            // RFC 6762 answers may omit the question. PacketTunnel's raw
            // mDNS path recovers it from the original payload (0x1000dce28).
            return match (dns::decode_name(query, 12), dns::parse(answer)) {
                (Ok((asked, _)), Ok(response)) => response
                    .answers
                    .iter()
                    .any(|record| record.name.eq_ignore_ascii_case(&asked)),
                _ => false,
            };
        }
        return answer[3] & 0x0f != 0 && answer[6..12] == [0; 6];
    }
    if answer[4..6] != [0, 1] {
        return false;
    }
    match (dns::decode_name(query, 12), dns::decode_name(answer, 12)) {
        (Ok((asked, a)), Ok((returned, b))) => {
            asked.eq_ignore_ascii_case(&returned)
                && query
                    .get(a..a + 4)
                    .is_some_and(|q| answer.get(b..b + 4) == Some(q))
        }
        _ => false,
    }
}

pub(super) fn dial(server: &DnsServer, timeout: Duration) -> io::Result<Pooled> {
    let addr = SocketAddr::new(server.host.parse().map_err(io::Error::other)?, server.port);
    if server.is_mdns {
        let sock = UdpSocket::bind(if addr.is_ipv4() {
            "0.0.0.0:0"
        } else {
            "[::]:0"
        })?;
        crate::poller::udp_no_connreset(&sock);
        sock.set_read_timeout(Some(timeout))?;
        sock.set_write_timeout(Some(timeout))?;
        sock.set_nonblocking(true)?;
        Ok(Pooled::Mdns(sock))
    } else if server.is_tcp() {
        TcpChannel::connect(addr).map(Pooled::Tcp)
    } else {
        let sock = udp_dial(addr, timeout)?;
        sock.set_nonblocking(true)?;
        Ok(Pooled::Udp {
            sock,
            fallback: None,
        })
    }
}
