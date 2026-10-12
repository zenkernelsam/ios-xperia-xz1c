//! A logical DNS query owns its clock and outstanding writes. Socket state
//! remains independent, so the fallback pool can join while primary replies
//! are still pending. No per-socket retry timer or timeout-to-TCP promotion.

#[cfg(test)]
use super::dns;
use super::native_compat::question_matches;
use super::native_tcp::{wait_ms, TcpChannel};
use super::query_clock::{QueryClock, Tick};
use super::{DnsServer, Kind, Pooled, Resolver};
use crate::poller::{self, PollFd, POLLIN, POLLOUT};
use std::collections::VecDeque;
use std::io;
#[cfg(test)]
use std::net::UdpSocket;
use std::net::{IpAddr, SocketAddr};
use std::sync::Arc;
use std::time::{Duration, Instant};

#[cfg(test)]
mod tests;

pub(super) struct Request<'a> {
    pub server: &'a DnsServer,
    pub qtype: u16,
    pub wire: Arc<[u8]>,
}

pub(super) struct Plan<'a, 'b> {
    pub primary: &'b [Request<'a>],
    pub fallback: &'b [Request<'a>],
    /// The configured fallback set can exist even when every write is gated.
    pub has_fallback: bool,
    pub initial_fallback: bool,
    pub mdns: bool,
}

pub(super) struct Progress<T> {
    pub completed: Option<T>,
    pub has_ip: bool,
}

#[derive(Clone, Copy, PartialEq, Eq)]
enum Transport {
    Datagram,
    Stream,
}

struct Slot {
    channel: usize,
    qtype: u16,
    wire: Arc<[u8]>,
    transport: Transport,
    /// aData/aaaaData/rawData increment count for each dispatched write.
    /// Credits are kept by socket+ID so unsolicited duplicates cannot spend
    /// another socket or family's outstanding writes.
    pending: usize,
    sent: bool,
    failed: bool,
}

struct Channel<'a> {
    server: &'a DnsServer,
    key: String,
    pooled: Option<Pooled>,
    datagrams: VecDeque<usize>,
    udp_redialed: bool,
    tcp_redialed: bool,
    connect_until: Option<Instant>,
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
        self.pooled.as_ref().is_some_and(Pooled::is_relay)
    }

    fn tcp(&mut self) -> Option<&mut TcpChannel> {
        match self.pooled.as_mut()? {
            Pooled::Tcp(tcp) => Some(tcp),
            Pooled::Udp { fallback, .. } => fallback.as_mut(),
            _ => None,
        }
    }

    fn replace_tcp(&mut self, timeout: Duration) -> io::Result<()> {
        let tcp = TcpChannel::connect(self.address())?;
        self.connect_until = tcp.is_connecting().then(|| Instant::now() + timeout);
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
    count: usize,
    clock: QueryClock,
    timeout: Duration,
    has_ip: bool,
    last_error: String,
}

impl Resolver {
    pub(super) fn native_fanout_supported<'a>(
        &self,
        mut servers: impl Iterator<Item = &'a DnsServer>,
    ) -> bool {
        !self.allow_dns_probe
            && servers.all(|server| {
                matches!(server.kind, Kind::Udp | Kind::Tcp)
                    && !server.is_dot()
                    && (server.proxy().is_none() || server.is_direct || server.kind == Kind::Udp)
                    && (server.host.parse::<IpAddr>().is_ok()
                        || (server.kind == Kind::Udp && self.effective_proxy(server).is_some()))
            })
    }

    pub(super) fn exchange_native<T>(
        &mut self,
        plan: Plan<'_, '_>,
        mut accept: impl FnMut(
            &mut Resolver,
            &DnsServer,
            u16,
            Vec<u8>,
            usize,
        ) -> Result<Progress<T>, String>,
    ) -> Result<(Option<T>, String), String> {
        let cancel = self.active_cancel.clone();
        let stopped = || cancel.as_ref().is_some_and(|c| c.stopped());
        if stopped() {
            return Err("DNS query cancelled".into());
        }
        let mut batch = Batch {
            channels: Vec::new(),
            slots: Vec::new(),
            count: 0,
            clock: QueryClock::new(Instant::now(), plan.mdns, plan.initial_fallback),
            timeout: self.timeout,
            has_ip: false,
            last_error: String::new(),
        };
        batch.append(self, plan.primary);
        // Zero writes in the initial dispatch elect the fallback pool at
        // once. clear: only drops encoded buffers; it is not completion.
        if batch.count == 0 && plan.has_fallback && !plan.mdns && !plan.initial_fallback {
            batch.clock.enter_fallback();
            batch.append(self, plan.fallback);
        }
        let mut buf = std::mem::take(&mut self.native_receive);
        let mut fds = std::mem::take(&mut self.native_poll);
        let result = (|| {
            let mut sources = Vec::new();
            loop {
                if stopped() {
                    return Err("DNS query cancelled".into());
                }
                // Submit every queued write before processing a completion.
                batch.write_datagrams(self);
                for channel in 0..batch.channels.len() {
                    if let Some(tcp) = batch.channels[channel].tcp() {
                        if let Err(error) = tcp.flush(false) {
                            batch.stream_error(channel, error, true);
                        }
                    }
                }
                for channel in 0..batch.channels.len() {
                    for transport in [Transport::Datagram, Transport::Stream] {
                        for _ in 0..32 {
                            if stopped() {
                                return Err("DNS query cancelled".into());
                            }
                            if !batch.live_on(channel, transport) {
                                break;
                            }
                            let received = if transport == Transport::Stream {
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
                                    if transport == Transport::Stream {
                                        batch.stream_error(channel, error, true);
                                    } else {
                                        batch.datagram_error(self, channel, error);
                                    }
                                    break;
                                }
                            };
                            let Some(index) = batch.match_reply(channel, transport, &answer) else {
                                continue;
                            };
                            if transport == Transport::Datagram
                                && answer[2] & 2 != 0
                                && !batch.channels[channel].server.is_mdns
                                && !batch.channels[channel].is_relay()
                            {
                                // Retained RFC 7766 truncated-response recovery;
                                // this is not the query timer's fallback action.
                                batch.truncated(index);
                                continue;
                            }
                            let remaining = batch.count - 1;
                            if stopped() {
                                return Err("DNS query cancelled".into());
                            }
                            match accept(
                                self,
                                batch.channels[channel].server,
                                batch.slots[index].qtype,
                                answer,
                                remaining,
                            ) {
                                Ok(progress) => {
                                    batch.slots[index].pending -= 1;
                                    batch.count = remaining;
                                    batch.has_ip = progress.has_ip;
                                    if progress.completed.is_some() || remaining == 0 {
                                        batch.clock.finish();
                                        return Ok(progress.completed);
                                    }
                                }
                                // Invalid messages do not consume a write or
                                // promote a silent/malformed UDP peer to TCP.
                                Err(error) => batch.last_error = error,
                            }
                        }
                    }
                }
                match batch
                    .clock
                    .fire(Instant::now(), batch.has_ip, plan.has_fallback)
                {
                    Tick::Finish | Tick::FlushMdns => return Ok(None),
                    Tick::Retry => {
                        // The base/native sockets have no timer-level
                        // transport fallback. A fallback-phase query closes
                        // here; plain UDP repeats only before that phase.
                        if batch.clock.fallback() {
                            return Ok(None);
                        }
                        batch.retry_datagrams();
                    }
                    Tick::Fallback => batch.append(self, plan.fallback),
                    Tick::Wait => {}
                }
                batch.expire_connections();
                batch.write_datagrams(self);
                fds.clear();
                sources.clear();
                let mut next = batch.clock.next().expect("active query clock");
                for channel in 0..batch.channels.len() {
                    if batch.live_on(channel, Transport::Datagram) {
                        let write = !batch.channels[channel].datagrams.is_empty();
                        if let Some(socket) = batch.channels[channel].packets() {
                            socket.packet_poll_set(&mut fds, write);
                            sources.resize(fds.len(), (channel, Transport::Datagram));
                        }
                    }
                    if batch.live_on(channel, Transport::Stream) {
                        if let Some(tcp) = batch.channels[channel].tcp() {
                            fds.push(PollFd::new(
                                tcp.socket(),
                                POLLIN | if tcp.wants_write() { POLLOUT } else { 0 },
                            ));
                            sources.push((channel, Transport::Stream));
                        }
                    }
                    if let Some(until) = batch.channels[channel].connect_until {
                        next = next.min(until);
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
                for (fd, &(channel, transport)) in fds.iter().zip(&sources) {
                    if fd.revents == 0 {
                        continue;
                    }
                    if transport == Transport::Stream {
                        if let Some(tcp) = batch.channels[channel].tcp() {
                            if let Err(error) = tcp.flush(true) {
                                batch.stream_error(channel, error, true);
                            }
                        }
                    } else if let Some(socket) = batch.channels[channel].packets() {
                        if let Err(error) = socket.packet_on_ready(fd) {
                            batch.datagram_error(self, channel, error);
                        }
                    }
                }
            }
        })();
        batch.restore(self);
        self.native_receive = buf;
        self.native_poll = fds;
        result.map(|result| (result, batch.last_error))
    }
}

impl<'a> Batch<'a> {
    fn append(&mut self, owner: &mut Resolver, requests: &[Request<'a>]) {
        for request in requests {
            let channel = match self
                .channels
                .iter()
                .position(|c| c.key == request.server.address())
            {
                Some(index) => index,
                None => {
                    let key = request.server.address().to_string();
                    let pooled = owner
                        .take_query_socket(request.server)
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
                        .map_err(|e| self.last_error = e.to_string())
                        .ok();
                    let connect_until = match &pooled {
                        Some(Pooled::Tcp(tcp)) if tcp.is_connecting() => {
                            Some(Instant::now() + self.timeout)
                        }
                        _ => None,
                    };
                    self.channels.push(Channel {
                        server: request.server,
                        key,
                        pooled,
                        datagrams: VecDeque::new(),
                        udp_redialed: false,
                        tcp_redialed: false,
                        connect_until,
                    });
                    self.channels.len() - 1
                }
            };
            let index = match self
                .slots
                .iter()
                .position(|s| s.channel == channel && s.wire[..2] == request.wire[..2])
            {
                Some(index) => index,
                None => {
                    let wire = request
                        .server
                        .ecs_apply(&request.wire)
                        .map(Arc::from)
                        .unwrap_or_else(|| Arc::clone(&request.wire));
                    let transport = if matches!(self.channels[channel].pooled, Some(Pooled::Tcp(_)))
                    {
                        Transport::Stream
                    } else {
                        Transport::Datagram
                    };
                    self.slots.push(Slot {
                        channel,
                        qtype: request.qtype,
                        wire,
                        transport,
                        pending: 0,
                        sent: false,
                        failed: false,
                    });
                    self.slots.len() - 1
                }
            };
            self.queue(index);
        }
    }

    fn queue(&mut self, index: usize) {
        let slot = &mut self.slots[index];
        let channel = &mut self.channels[slot.channel];
        let queued = if slot.transport == Transport::Stream {
            channel
                .tcp()
                .is_some_and(|tcp| tcp.queue(Arc::clone(&slot.wire)).is_ok())
        } else if channel.packets().is_some() {
            channel.datagrams.push_back(index);
            true
        } else {
            false
        };
        if queued {
            slot.pending += 1;
            self.count += 1;
            slot.failed = false;
            if slot.transport == Transport::Stream {
                slot.sent = true;
            }
        }
    }

    fn live_on(&self, channel: usize, transport: Transport) -> bool {
        self.slots
            .iter()
            .any(|s| s.channel == channel && s.transport == transport && s.pending > 0 && !s.failed)
    }

    fn retry_datagrams(&mut self) {
        // writeTo:again visits each participating socket and both questions,
        // including a form that previously produced NODATA. Bytes are shared.
        for index in 0..self.slots.len() {
            let slot = &self.slots[index];
            if slot.transport == Transport::Datagram
                && !self.channels[slot.channel].server.is_mdns
                && !self.channels[slot.channel].is_relay()
            {
                self.queue(index);
            }
        }
    }

    fn write_datagrams(&mut self, owner: &mut Resolver) {
        for channel in 0..self.channels.len() {
            // One FIFO per socket preserves AAAA/A ordering even if the
            // kernel applied backpressure when a retry was enqueued.
            for _ in 0..32 {
                let Some(&index) = self.channels[channel].datagrams.front() else {
                    break;
                };
                let slot = &self.slots[index];
                if slot.transport != Transport::Datagram || slot.pending == 0 || slot.failed {
                    self.channels[channel].datagrams.pop_front();
                    continue;
                }
                let server = self.channels[channel].server;
                let Some(socket) = self.channels[channel].packets() else {
                    break;
                };
                let result = socket.send_packet(server, &slot.wire);
                match result {
                    Ok(()) => {
                        self.slots[index].sent = true;
                        self.channels[channel].datagrams.pop_front();
                    }
                    Err(e)
                        if matches!(
                            e.kind(),
                            io::ErrorKind::WouldBlock | io::ErrorKind::Interrupted
                        ) =>
                    {
                        break
                    }
                    Err(error) => {
                        self.datagram_error(owner, channel, error);
                        break;
                    }
                }
            }
        }
    }

    fn match_reply(&self, channel: usize, transport: Transport, answer: &[u8]) -> Option<usize> {
        if answer.len() < 12 || answer[2] & 0x80 == 0 {
            return None;
        }
        self.slots.iter().position(|slot| {
            slot.channel == channel
                && slot.transport == transport
                && slot.pending > 0
                && !slot.failed
                && slot.sent
                && slot.wire[..2] == answer[..2]
                && question_matches(&slot.wire, answer, self.channels[channel].server.is_mdns)
        })
    }

    fn truncated(&mut self, index: usize) {
        let channel = self.slots[index].channel;
        self.count -= self.slots[index].pending;
        self.slots[index].pending = 0;
        self.slots[index].transport = Transport::Stream;
        self.channels[channel]
            .datagrams
            .retain(|queued| *queued != index);
        if self.channels[channel].tcp().is_none() {
            if let Err(error) = self.channels[channel].replace_tcp(self.timeout) {
                self.last_error = error.to_string();
                self.slots[index].failed = true;
                return;
            }
        }
        self.queue(index);
        self.clock.delay(Instant::now());
    }

    fn expire_connections(&mut self) {
        for channel in 0..self.channels.len() {
            if self.channels[channel]
                .tcp()
                .is_some_and(|tcp| !tcp.is_connecting())
            {
                self.channels[channel].connect_until = None;
            }
            if self.channels[channel]
                .connect_until
                .is_some_and(|until| Instant::now() >= until)
            {
                self.stream_error(
                    channel,
                    io::Error::new(io::ErrorKind::TimedOut, "DNS connect timed out"),
                    false,
                );
            }
        }
    }

    fn stream_error(&mut self, channel: usize, error: io::Error, may_retry: bool) {
        self.last_error = error.to_string();
        let retry = may_retry && !self.channels[channel].tcp_redialed;
        self.channels[channel].tcp_redialed = true;
        self.channels[channel].connect_until = None;
        match self.channels[channel].pooled.as_mut() {
            Some(Pooled::Udp { fallback, .. }) => {
                fallback.take();
            }
            _ => {
                self.channels[channel].pooled.take();
            }
        }
        let retry = retry && self.channels[channel].replace_tcp(self.timeout).is_ok();
        for slot in &mut self.slots {
            if slot.channel != channel || slot.transport != Transport::Stream || slot.pending == 0 {
                continue;
            }
            slot.failed = !retry;
            if retry {
                for _ in 0..slot.pending {
                    if self.channels[channel]
                        .tcp()
                        .unwrap()
                        .queue(Arc::clone(&slot.wire))
                        .is_err()
                    {
                        slot.failed = true;
                        break;
                    }
                }
            }
        }
    }

    fn datagram_error(&mut self, owner: &mut Resolver, channel: usize, error: io::Error) {
        self.last_error = error.to_string();
        let retry = !self.channels[channel].udp_redialed;
        self.channels[channel].udp_redialed = true;
        if retry {
            if let Ok(mut replacement) = owner.dial_query_socket(self.channels[channel].server) {
                if let (Pooled::Udp { fallback: new, .. }, Some(Pooled::Udp { fallback, .. })) =
                    (&mut replacement, &mut self.channels[channel].pooled)
                {
                    *new = fallback.take();
                }
                self.channels[channel].pooled = Some(replacement);
                // A control close can arrive after every payload was accepted.
                // Reopening the association must requeue outstanding writes,
                // without inventing new response credits or changing wire IDs.
                self.channels[channel].datagrams.clear();
                for (index, slot) in self.slots.iter_mut().enumerate() {
                    if slot.channel == channel && slot.transport == Transport::Datagram {
                        slot.sent = false;
                        slot.failed = false;
                        self.channels[channel]
                            .datagrams
                            .extend(std::iter::repeat_n(index, slot.pending));
                    }
                }
                return;
            }
        }
        self.channels[channel].datagrams.clear();
        if self.channels[channel].is_relay() {
            self.channels[channel].pooled.take();
        }
        for slot in &mut self.slots {
            if slot.channel == channel && slot.transport == Transport::Datagram {
                slot.failed = true;
            }
        }
    }

    fn restore(&mut self, owner: &mut Resolver) {
        self.clock.finish();
        for channel in &mut self.channels {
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
                owner.sockets.insert(
                    std::mem::take(&mut channel.key),
                    channel.pooled.take().unwrap(),
                );
            }
        }
    }
}
