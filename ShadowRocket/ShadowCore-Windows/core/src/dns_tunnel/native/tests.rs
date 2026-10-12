use super::super::{cancel::Cancel, DnsResult, Pool, ResolveOptions, SharedResolver, Upstreams};
use super::*;
use std::io::{Read, Write};
use std::net::{Ipv4Addr, Ipv6Addr, TcpListener, TcpStream};
use std::sync::{mpsc, Mutex};
use std::thread;

fn udp() -> UdpSocket {
    let sock = UdpSocket::bind("127.0.0.1:0").unwrap();
    sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
        .unwrap();
    sock
}

fn receive(sock: &UdpSocket) -> (Vec<u8>, SocketAddr) {
    let mut buf = [0u8; 2048];
    let (n, from) = sock.recv_from(&mut buf).unwrap();
    (buf[..n].to_vec(), from)
}

fn question_type(query: &[u8]) -> u16 {
    let end = query.len();
    u16::from_be_bytes([query[end - 4], query[end - 3]])
}

// Independent fixture encoding: never use the response builder under test.
fn reply(query: &[u8], data: &[u8]) -> Vec<u8> {
    let mut out = query.to_vec();
    out[2..4].copy_from_slice(&0x8180u16.to_be_bytes());
    out[6..8].copy_from_slice(&u16::from(!data.is_empty()).to_be_bytes());
    if !data.is_empty() {
        out.extend_from_slice(&[0xc0, 0x0c]);
        out.extend_from_slice(&question_type(query).to_be_bytes());
        out.extend_from_slice(&1u16.to_be_bytes());
        out.extend_from_slice(&300u32.to_be_bytes());
        out.extend_from_slice(&(data.len() as u16).to_be_bytes());
        out.extend_from_slice(data);
    }
    out
}

fn framed(body: &[u8]) -> Vec<u8> {
    let mut out = (body.len() as u16).to_be_bytes().to_vec();
    out.extend_from_slice(body);
    out
}

fn accept(listener: &TcpListener) -> TcpStream {
    crate::poller::poll_one(
        crate::poller::socket(listener),
        POLLIN,
        crate::testscale::dur_secs(2).as_millis() as i32,
    )
    .unwrap();
    listener.set_nonblocking(true).unwrap();
    let (sock, _) = listener.accept().unwrap();
    sock.set_nonblocking(false).unwrap();
    sock.set_read_timeout(Some(crate::testscale::dur_secs(2)))
        .unwrap();
    sock.set_write_timeout(Some(crate::testscale::dur_secs(2)))
        .unwrap();
    sock
}

fn frame(sock: &mut TcpStream) -> Vec<u8> {
    let mut prefix = [0u8; 2];
    sock.read_exact(&mut prefix).unwrap();
    let mut body = vec![0u8; u16::from_be_bytes(prefix) as usize];
    sock.read_exact(&mut body).unwrap();
    body
}

fn resolver(servers: Vec<DnsServer>) -> Resolver {
    let mut upstreams = Upstreams::new();
    upstreams.set(Pool::System, servers);
    Resolver::new(upstreams)
}

fn a_only() -> ResolveOptions {
    ResolveOptions {
        supports_ipv6: false,
        ..Default::default()
    }
}

fn lookup(
    mut resolver: Resolver,
    host: &'static str,
    options: ResolveOptions,
) -> (
    mpsc::Receiver<Result<DnsResult, String>>,
    thread::JoinHandle<Resolver>,
) {
    let (tx, rx) = mpsc::channel();
    let handle = thread::spawn(move || {
        let result = resolver.resolve(host, &options, 0);
        tx.send(result).unwrap();
        resolver
    });
    (rx, handle)
}

#[test]
fn every_udp_upstream_gets_aaaa_then_a_before_any_answer() {
    let slow = udp();
    let fast = udp();
    let resolver = resolver(vec![
        DnsServer::udp(slow.local_addr().unwrap()),
        DnsServer::udp(fast.local_addr().unwrap()),
    ]);
    let (done, worker) = lookup(resolver, "fanout.test", ResolveOptions::default());
    let (slow6, slow_peer) = receive(&slow);
    let (slow4, slow_peer2) = receive(&slow);
    let (fast6, fast_peer) = receive(&fast);
    let (fast4, fast_peer2) = receive(&fast);
    assert_eq!([question_type(&slow6), question_type(&slow4)], [28, 1]);
    assert_eq!([question_type(&fast6), question_type(&fast4)], [28, 1]);
    assert_eq!(slow_peer, slow_peer2);
    assert_eq!(fast_peer, fast_peer2);
    assert_eq!(slow6, fast6, "all upstreams share the same AAAA wire ID");
    assert_eq!(slow4, fast4, "all upstreams share the same A wire ID");
    fast.send_to(&reply(&fast4, &[93, 184, 216, 8]), fast_peer)
        .unwrap();
    let early = done.recv_timeout(crate::testscale::dur_ms(250));
    // Release the loser only after observing completion; do not leave a
    // failed implementation parked in the fixture.
    slow.send_to(&reply(&slow4, &[93, 184, 216, 7]), slow_peer)
        .unwrap();
    slow.send_to(&reply(&slow6, &[]), slow_peer).unwrap();
    fast.send_to(&reply(&fast6, &[]), fast_peer).unwrap();
    let resolver = worker.join().unwrap();
    assert_eq!(
        early
            .expect("fast server waited for slow server")
            .unwrap()
            .ip4,
        Some(Ipv4Addr::new(93, 184, 216, 8))
    );
    assert_eq!(resolver.cached(), 1);
    assert_eq!(resolver.sockets.len(), 2);

    // Reuse the exact sockets while their old losing datagrams are queued.
    let (done, worker) = lookup(resolver, "next-fanout.test", a_only());
    let (next_slow, reused_slow) = receive(&slow);
    let (next_fast, reused_fast) = receive(&fast);
    assert_eq!(slow_peer, reused_slow);
    assert_eq!(fast_peer, reused_fast);
    assert_ne!(&next_slow[..2], &slow4[..2]);
    fast.send_to(&reply(&next_fast, &[93, 184, 216, 9]), reused_fast)
        .unwrap();
    let result = done
        .recv_timeout(crate::testscale::dur_secs(1))
        .unwrap()
        .unwrap();
    let resolver = worker.join().unwrap();
    assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 9)));
    assert_eq!(
        resolver.context.entries.read().unwrap()["fanout.test"].ip4,
        Some(Ipv4Addr::new(93, 184, 216, 8)),
        "late loser replaced a completed result"
    );
}

#[test]
fn duplicate_and_wrong_question_replies_do_not_consume_pending_slots() {
    let first = udp();
    let second = udp();
    let mut resolver = resolver(vec![
        DnsServer::udp(first.local_addr().unwrap()),
        DnsServer::udp(second.local_addr().unwrap()),
    ]);
    resolver.ipv6_enabled = true;
    let options = ResolveOptions {
        prefer_ipv6: true,
        ..Default::default()
    };
    let (done, worker) = lookup(resolver, "duplicate.test", options);
    let (_first6, from1) = receive(&first);
    let (first4, _) = receive(&first);
    let (second6, from2) = receive(&second);
    let (_second4, _) = receive(&second);
    let a = reply(&first4, &[93, 184, 216, 7]);
    for _ in 0..4 {
        first.send_to(&a, from1).unwrap();
    }
    let id = u16::from_be_bytes([second6[0], second6[1]]);
    let wrong = dns::query(id, "wrong.test", dns::TYPE_AAAA).unwrap();
    let v6 = "2001:4860:4860::8888".parse::<Ipv6Addr>().unwrap().octets();
    second.send_to(&reply(&wrong, &v6), from2).unwrap();
    let premature = done.recv_timeout(crate::testscale::dur_ms(50));
    second.send_to(&reply(&second6, &v6), from2).unwrap();
    let result = match premature {
        Ok(result) => {
            worker.join().unwrap();
            panic!("duplicate/foreign response completed query: {result:?}");
        }
        Err(_) => done
            .recv_timeout(crate::testscale::dur_secs(1))
            .unwrap()
            .unwrap(),
    };
    worker.join().unwrap();
    assert_eq!(result.ip4, Some(Ipv4Addr::new(93, 184, 216, 7)));
    assert_eq!(result.ip6, Some(Ipv6Addr::from(v6)));
}

#[test]
fn tcp_upstreams_receive_both_frames_before_any_response() {
    let first = TcpListener::bind("127.0.0.1:0").unwrap();
    let second = TcpListener::bind("127.0.0.1:0").unwrap();
    let resolver = resolver(
        [&first, &second]
            .iter()
            .map(|s| DnsServer::parse(&format!("tcp://{}", s.local_addr().unwrap())).unwrap())
            .collect(),
    );
    let (done, worker) = lookup(resolver, "tcp-fanout.test", ResolveOptions::default());
    let mut slow = accept(&first);
    let mut fast = accept(&second);
    let slow6 = frame(&mut slow);
    let slow4 = frame(&mut slow);
    let fast6 = frame(&mut fast);
    let fast4 = frame(&mut fast);
    assert_eq!([question_type(&slow6), question_type(&slow4)], [28, 1]);
    assert_eq!([question_type(&fast6), question_type(&fast4)], [28, 1]);
    let answer = framed(&reply(&fast4, &[93, 184, 216, 8]));
    fast.write_all(&answer[..1]).unwrap();
    fast.write_all(&answer[1..]).unwrap();
    let early = done.recv_timeout(crate::testscale::dur_ms(250));
    let _ = slow.write_all(&framed(&reply(&slow4, &[93, 184, 216, 7])));
    worker.join().unwrap();
    assert_eq!(
        early
            .expect("TCP fanout waited on its first server")
            .unwrap()
            .ip4,
        Some(Ipv4Addr::new(93, 184, 216, 8))
    );
}

#[test]
fn udp_tcp_fallback_does_not_block_another_upstream() {
    let slow = udp();
    let listener = TcpListener::bind(slow.local_addr().unwrap()).unwrap();
    let fast = udp();
    let resolver = resolver(vec![
        DnsServer::udp(slow.local_addr().unwrap()),
        DnsServer::udp(fast.local_addr().unwrap()),
    ]);
    let (done, worker) = lookup(resolver, "tc-fanout.test", a_only());
    let (slow_question, slow_from) = receive(&slow);
    let (fast_question, fast_from) = receive(&fast);
    let mut truncated = reply(&slow_question, &[]);
    truncated[2] |= 2;
    slow.send_to(&truncated, slow_from).unwrap();
    let mut fallback = accept(&listener);
    assert_eq!(
        frame(&mut fallback),
        slow_question,
        "fallback changed the query or wire ID"
    );
    fast.send_to(&reply(&fast_question, &[93, 184, 216, 8]), fast_from)
        .unwrap();
    let early = done.recv_timeout(crate::testscale::dur_ms(250));
    let _ = fallback.write_all(&framed(&reply(&slow_question, &[93, 184, 216, 7])));
    let resolver = worker.join().unwrap();
    assert_eq!(
        early
            .expect("held TCP fallback blocked a ready UDP answer")
            .unwrap()
            .ip4,
        Some(Ipv4Addr::new(93, 184, 216, 8))
    );
    assert_eq!(
        resolver.sockets.len(),
        2,
        "fallback must stay on its UDP parent"
    );
}

#[test]
fn timeout_retains_tcp_partial_frame_and_discards_its_late_id() {
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let mut resolver = resolver(vec![DnsServer::parse(&format!(
        "tcp://{}",
        listener.local_addr().unwrap()
    ))
    .unwrap()])
    .with_timeout(crate::testscale::dur_ms(100));
    let (done_tx, done) = mpsc::channel();
    let worker = thread::spawn(move || {
        done_tx
            .send(resolver.resolve("old-frame.test", &a_only(), 0))
            .unwrap();
        done_tx
            .send(resolver.resolve("new-frame.test", &a_only(), 0))
            .unwrap();
        resolver
    });
    let mut peer = accept(&listener);
    let first = frame(&mut peer);
    let old = framed(&reply(&first, &[93, 184, 216, 7]));
    peer.write_all(&old[..1]).unwrap();
    assert!(
        done.recv_timeout(crate::testscale::dur_secs(3))
            .unwrap()
            .is_err(),
        "partial prefix escaped the query deadline"
    );
    let second = frame(&mut peer);
    assert_ne!(&first[..2], &second[..2]);
    peer.write_all(&old[1..]).unwrap();
    peer.write_all(&framed(&reply(&second, &[93, 184, 216, 8])))
        .unwrap();
    assert_eq!(
        done.recv_timeout(crate::testscale::dur_secs(1))
            .unwrap()
            .unwrap()
            .ip4,
        Some(Ipv4Addr::new(93, 184, 216, 8))
    );
    let resolver = worker.join().unwrap();
    assert_eq!(resolver.sockets.len(), 1);
    assert!(!resolver
        .context
        .entries
        .read()
        .unwrap()
        .contains_key("old-frame.test"));
}

#[test]
fn cancellation_wakes_native_udp_and_tcp_without_waiting_for_a_reply() {
    for tcp in [false, true] {
        let datagram = udp();
        let listener = TcpListener::bind(datagram.local_addr().unwrap()).unwrap();
        let server = if tcp {
            DnsServer::parse(&format!("tcp://{}", listener.local_addr().unwrap())).unwrap()
        } else {
            DnsServer::udp(datagram.local_addr().unwrap())
        };
        let mut resolver = resolver(vec![server]);
        let cancel = Cancel::new().unwrap();
        let stop = cancel.clone();
        let (done_tx, done) = mpsc::channel();
        let worker = thread::spawn(move || {
            done_tx
                .send(resolver.resolve_cancellable("cancel-native.test", &a_only(), 0, &cancel))
                .unwrap();
            resolver
        });
        let mut peer = tcp.then(|| accept(&listener));
        let (query, from) = match &mut peer {
            Some(peer) => (frame(peer), datagram.local_addr().unwrap()),
            None => receive(&datagram),
        };
        stop.stop();
        let early = done.recv_timeout(crate::testscale::dur_ms(100));
        let answer = reply(&query, &[93, 184, 216, 7]);
        if let Some(peer) = &mut peer {
            let _ = peer.write_all(&framed(&answer));
        } else {
            datagram.send_to(&answer, from).unwrap();
        }
        let resolver = worker.join().unwrap();
        assert!(early
            .expect("cancellation waited on the network")
            .unwrap_err()
            .contains("cancelled"));
        assert_eq!(resolver.cached(), 0, "cancelled response entered the cache");
    }
}

#[test]
fn raw_packet_fanout_restores_client_id_from_the_fast_upstream() {
    let slow = udp();
    let fast = udp();
    let mut resolver = resolver(vec![
        DnsServer::udp(slow.local_addr().unwrap()),
        DnsServer::udp(fast.local_addr().unwrap()),
    ]);
    let packet = dns::query_a(0xf301, "raw-fanout.test").unwrap();
    let (done_tx, done) = mpsc::channel();
    let worker = thread::spawn(move || done_tx.send(resolver.resolve_wire(&packet, 0)).unwrap());
    let (slow_query, _) = receive(&slow);
    let (fast_query, from) = receive(&fast);
    assert_eq!(slow_query, fast_query);
    assert_ne!(&fast_query[..2], &0xf301u16.to_be_bytes());
    fast.send_to(&reply(&fast_query, &[93, 184, 216, 8]), from)
        .unwrap();
    let answer = done
        .recv_timeout(crate::testscale::dur_secs(1))
        .unwrap()
        .unwrap();
    worker.join().unwrap();
    assert_eq!(&answer[..2], &0xf301u16.to_be_bytes());
    assert_eq!(
        dns::parse(&answer).unwrap().addresses(),
        [Ipv4Addr::new(93, 184, 216, 8)]
    );
}

#[test]
fn default_lookup_flags_follow_interface_and_probe_without_transport_lock() {
    let mut resolver = Resolver::new(Upstreams::new());
    resolver.update_interface("test".into(), 1, true, true, 1, false, false);
    let shared = SharedResolver::new(resolver);
    let mut owner = shared.resolver.lock().unwrap();
    // A disabled family must not be sent merely because the public options
    // struct has a dual-stack default. Reading the facade must stay lock-free.
    let options = shared.default_options();
    assert!(options.supports_ipv4);
    assert!(!options.supports_ipv6);
    owner.update_interface("test".into(), 1, true, true, 1, true, false);
    owner.set_prefer_ipv6(true);
    let options = shared.default_options();
    assert!(options.supports_ipv4 && options.supports_ipv6 && options.prefer_ipv6);
    owner.update_ipv6_preference(0); // No probe server => negative verdict.
    assert!(!shared.default_options().supports_ipv6);
    owner.update_interface("v6-only".into(), 2, false, true, 0, false, false);
    let options = shared.default_options();
    assert!(!options.supports_ipv4 && options.supports_ipv6);
}

#[test]
fn mdns_accepts_a_questionless_answer_only_for_the_asked_name() {
    let peer = udp();
    let mut server = DnsServer::udp(peer.local_addr().unwrap());
    server.is_mdns = true;
    let (done, worker) = lookup(
        resolver(vec![server]),
        "multicast.test",
        ResolveOptions {
            mdns: true,
            ..a_only()
        },
    );
    let (question, from) = receive(&peer);
    let answer = |name: &[u8]| {
        let mut answer = question[..12].to_vec();
        answer[2..4].copy_from_slice(&0x8400u16.to_be_bytes());
        answer[4..6].copy_from_slice(&0u16.to_be_bytes());
        answer[6..8].copy_from_slice(&1u16.to_be_bytes());
        answer.extend_from_slice(name);
        answer.extend_from_slice(&[0, 1, 0x80, 1]); // A, cache-flush IN
        answer.extend_from_slice(&120u32.to_be_bytes());
        answer.extend_from_slice(&[0, 4, 93, 184, 216, 8]);
        answer
    };
    peer.send_to(&answer(b"\x05wrong\x04test\x00"), from)
        .unwrap();
    let premature = done.recv_timeout(crate::testscale::dur_ms(50));
    peer.send_to(&answer(&question[12..question.len() - 4]), from)
        .unwrap();
    let correct = done.recv_timeout(crate::testscale::dur_secs(1));
    worker.join().unwrap();
    assert!(
        premature.is_err(),
        "unrelated mDNS answer consumed the query"
    );
    assert_eq!(
        correct.unwrap().unwrap().ip4,
        Some(Ipv4Addr::new(93, 184, 216, 8))
    );
}

#[test]
fn a_partial_address_finishes_at_the_query_tick_without_retry_or_tcp() {
    let peer = udp();
    let listener = TcpListener::bind(peer.local_addr().unwrap()).unwrap();
    listener.set_nonblocking(true).unwrap();
    let mut resolver = resolver(vec![DnsServer::udp(peer.local_addr().unwrap())]);
    resolver.ipv6_enabled = true;
    let (done, worker) = lookup(
        resolver,
        "partial-clock.test",
        ResolveOptions {
            prefer_ipv6: true,
            ..Default::default()
        },
    );
    let (aaaa, from) = receive(&peer);
    let (a, _) = receive(&peer);
    assert_eq!([question_type(&aaaa), question_type(&a)], [28, 1]);
    peer.send_to(&reply(&a, &[93, 184, 216, 7]), from).unwrap();
    let completed = done.recv_timeout(crate::testscale::dur_secs(3));
    let unexpected_tcp = listener.accept().is_ok();
    let _resolver = worker.join().unwrap();
    peer.set_nonblocking(true).unwrap();
    let repeated = peer.recv_from(&mut [0u8; 2048]).is_ok();
    assert_eq!(
        completed.unwrap().unwrap().ip4,
        Some(Ipv4Addr::new(93, 184, 216, 7))
    );
    assert!(
        !repeated,
        "a query with a partial address was retransmitted"
    );
    assert!(
        !unexpected_tcp,
        "a silent family was promoted to TCP without TC"
    );
}

#[test]
fn fallback_pool_joins_without_retiring_primary_host_or_packet_queries() {
    for raw in [false, true] {
        let primary = udp();
        let fallback = udp();
        let mut upstreams = Upstreams::new();
        upstreams.push(Pool::System, DnsServer::udp(primary.local_addr().unwrap()));
        upstreams.push(
            Pool::Fallback,
            DnsServer::udp(fallback.local_addr().unwrap()),
        );
        let mut resolver = Resolver::new(upstreams);
        let (done_tx, done) = mpsc::channel();
        let worker = thread::spawn(move || {
            let result = if raw {
                let query = dns::query_a(0x7171, "join-clock.test").unwrap();
                resolver
                    .resolve_wire_named(&query, &["system".into()], None)
                    .and_then(|wire| dns::parse(&wire))
                    .map(|answer| answer.addresses().first().copied())
            } else {
                resolver
                    .resolve_named("join-clock.test", &["system"], &a_only(), 0)
                    .map(|answer| answer.ip4)
            };
            done_tx.send(result).unwrap();
            resolver
        });
        let (first, primary_from) = receive(&primary);
        let (repeated, _) = receive(&primary);
        assert_eq!(first, repeated, "the retry changed its question or ID");
        let (fallback_query, fallback_from) = receive(&fallback);
        assert_eq!(
            first, fallback_query,
            "the fallback pool got a different logical query"
        );
        // The primary can still win after the fallback pool joined. Hold
        // the fallback answer until this completion has been observed.
        primary
            .send_to(&reply(&first, &[93, 184, 216, 7]), primary_from)
            .unwrap();
        let early = done.recv_timeout(crate::testscale::dur_secs(1));
        fallback
            .send_to(&reply(&fallback_query, &[93, 184, 216, 8]), fallback_from)
            .unwrap();
        let _resolver = worker.join().unwrap();
        assert_eq!(
            early.unwrap().unwrap(),
            Some(Ipv4Addr::new(93, 184, 216, 7)),
            "fallback dispatch retired the still-pending primary (raw={raw})"
        );
    }
}

#[test]
fn opaque_fallback_keeps_primary_native_fanout_for_host_and_packet_queries() {
    for raw in [false, true] {
        let slow = udp();
        let fast = udp();
        let unused_tls = TcpListener::bind("127.0.0.1:0").unwrap();
        unused_tls.set_nonblocking(true).unwrap();
        let mut upstreams = Upstreams::new();
        for peer in [&slow, &fast] {
            upstreams.push(Pool::System, DnsServer::udp(peer.local_addr().unwrap()));
        }
        upstreams.push(
            Pool::Fallback,
            DnsServer::parse(&format!("tls://{}", unused_tls.local_addr().unwrap())).unwrap(),
        );
        let mut resolver = Resolver::new(upstreams);
        let (done_tx, done) = mpsc::channel();
        let worker = thread::spawn(move || {
            let result = if raw {
                let packet = dns::query_a(0x2727, "opaque-fallback.test").unwrap();
                resolver
                    .resolve_wire_named(&packet, &["system".into()], None)
                    .and_then(|wire| dns::parse(&wire))
                    .map(|answer| answer.addresses().first().copied())
            } else {
                resolver
                    .resolve_named("opaque-fallback.test", &["system"], &a_only(), 0)
                    .map(|answer| answer.ip4)
            };
            done_tx.send(result).unwrap();
            resolver
        });
        let (slow_question, slow_from) = receive(&slow);
        let (fast_question, fast_from) = receive(&fast);
        assert_eq!(slow_question, fast_question);
        fast.send_to(&reply(&fast_question, &[93, 184, 216, 8]), fast_from)
            .unwrap();
        let early = done.recv_timeout(crate::testscale::dur_secs(1));
        slow.send_to(&reply(&slow_question, &[93, 184, 216, 7]), slow_from)
            .unwrap();
        let _resolver = worker.join().unwrap();
        assert_eq!(
            early.unwrap().unwrap(),
            Some(Ipv4Addr::new(93, 184, 216, 8))
        );
        assert!(
            matches!(unused_tls.accept(), Err(e) if e.kind() == io::ErrorKind::WouldBlock),
            "an unneeded TLS fallback was dialed"
        );
    }
}

type ProxyQuestions = Arc<Mutex<Vec<(String, u16, u16)>>>;

fn socks_control(listener: &TcpListener, relay_port: u16) -> TcpStream {
    let mut control = accept(listener);
    control
        .set_read_timeout(Some(crate::testscale::dur_secs(10)))
        .unwrap();
    let mut hello = [0u8; 2];
    control.read_exact(&mut hello).unwrap();
    assert_eq!(hello[0], 5);
    let mut methods = vec![0; hello[1] as usize];
    control.read_exact(&mut methods).unwrap();
    assert!(methods.contains(&0));
    control.write_all(&[5, 0]).unwrap();
    let mut command = [0u8; 4];
    control.read_exact(&mut command).unwrap();
    assert_eq!(
        &command[..3],
        &[5, 3, 0],
        "plain DNS must use the node's UDP associate"
    );
    let address_len = match command[3] {
        1 => 6,
        4 => 18,
        3 => {
            let mut size = [0];
            control.read_exact(&mut size).unwrap();
            size[0] as usize + 2
        }
        _ => panic!("invalid request address type"),
    };
    control.read_exact(&mut vec![0u8; address_len]).unwrap();
    let mut bound = vec![5, 0, 0, 1, 127, 0, 0, 1];
    bound.extend_from_slice(&relay_port.to_be_bytes());
    control.write_all(&bound).unwrap();
    control
}

fn socks_dns_peer(
    serves: usize,
    truncated: bool,
) -> (SocketAddr, ProxyQuestions, thread::JoinHandle<()>) {
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let address = listener.local_addr().unwrap();
    let relay = udp();
    let relay_port = relay.local_addr().unwrap().port();
    let seen = Arc::new(Mutex::new(Vec::new()));
    let seen_peer = Arc::clone(&seen);
    let worker = thread::spawn(move || {
        let mut control = socks_control(&listener, relay_port);
        for _ in 0..serves {
            let (packet, from) = receive(&relay);
            assert_eq!(&packet[..3], &[0, 0, 0]);
            let (host, offset) = match packet[3] {
                1 => (
                    Ipv4Addr::new(packet[4], packet[5], packet[6], packet[7]).to_string(),
                    8,
                ),
                3 => {
                    let n = packet[4] as usize;
                    (String::from_utf8(packet[5..5 + n].to_vec()).unwrap(), 5 + n)
                }
                _ => panic!("unexpected outbound address type"),
            };
            let port = u16::from_be_bytes([packet[offset], packet[offset + 1]]);
            let query = &packet[offset + 2..];
            seen_peer
                .lock()
                .unwrap()
                .push((host, port, question_type(query)));
            let mut response = reply(query, if truncated { &[] } else { &[93, 184, 216, 8] });
            if truncated {
                response[2] |= 2;
            }
            let mut framed = vec![0, 0, 0, 1, 127, 0, 0, 1];
            framed.extend_from_slice(&port.to_be_bytes());
            framed.extend_from_slice(&response);
            relay.send_to(&framed, from).unwrap();
        }
        // The DNS socket owns the associate control connection until it is
        // dropped; premature close or an extra TCP association cannot pass.
        assert_eq!(control.read(&mut [0u8; 1]).unwrap(), 0);
        if serves == 0 {
            // The silent-peer case records every datagram after the query
            // ends, so retry ticks cannot hide behind a canned response.
            relay.set_nonblocking(true).unwrap();
            let mut wire = [0u8; 2048];
            while let Ok((n, _)) = relay.recv_from(&mut wire) {
                assert_eq!(&wire[..4], &[0, 0, 0, 1]);
                seen_peer.lock().unwrap().push((
                    "silent".into(),
                    u16::from_be_bytes([wire[8], wire[9]]),
                    question_type(&wire[10..n]),
                ));
            }
        }
    });
    (address, seen, worker)
}

fn proxy_resolver(dns: DnsServer, node: SocketAddr, host: &str) -> Resolver {
    resolver(vec![dns]).with_proxy_paths(std::collections::HashMap::from([(
        "hop".into(),
        vec![crate::backend::Server {
            kind: "Socks5".into(),
            host: host.into(),
            port: node.port(),
            udp: 1,
            ..Default::default()
        }],
    )]))
}

#[test]
fn plain_dns_proxy_reuses_association_and_preserves_destination() {
    for (node_host, dns_host) in [
        ("127.0.0.1", "127.0.0.1"),
        ("localhost", "resolver.audit.invalid"),
    ] {
        let direct = udp();
        let port = direct.local_addr().unwrap().port();
        let (node, seen, worker) = socks_dns_peer(2, false);
        let server = DnsServer::parse(&format!("udp://{dns_host}:{port}#proxy=hop")).unwrap();
        let mut resolver = proxy_resolver(server, node, node_host);
        for host in ["first-proxy.test", "second-proxy.test"] {
            assert_eq!(
                resolver.resolve(host, &a_only(), 0).unwrap().ip4,
                Some(Ipv4Addr::new(93, 184, 216, 8))
            );
        }
        assert!(matches!(
            resolver.sockets.values().next(),
            Some(Pooled::Relay(_))
        ));
        drop(resolver);
        worker.join().unwrap();
        assert_eq!(
            *seen.lock().unwrap(),
            vec![(dns_host.into(), port, 1), (dns_host.into(), port, 1)]
        );
        direct.set_nonblocking(true).unwrap();
        assert!(
            matches!(direct.recv_from(&mut [0u8; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock),
            "proxy-bound DNS leaked directly to the resolver"
        );
    }
}

#[test]
fn closed_proxy_control_does_not_replay_and_the_next_lookup_redials() {
    for mode in ["host", "raw", "compat", "legacy"] {
        let listener = TcpListener::bind("127.0.0.1:0").unwrap();
        let node = listener.local_addr().unwrap();
        let first = udp();
        let second = udp();
        let direct = udp();
        let (finished_tx, finished_rx) = mpsc::channel();
        let (checked_tx, checked_rx) = mpsc::channel();
        let worker = thread::spawn(move || {
            let control = socks_control(&listener, first.local_addr().unwrap().port());
            let (original, _) = receive(&first);
            assert_eq!(&original[..4], &[0, 0, 0, 1]);
            control.shutdown(std::net::Shutdown::Both).unwrap();
            drop(control);
            finished_rx
                .recv_timeout(crate::testscale::dur_secs(10))
                .unwrap();
            assert!(
                matches!(listener.accept(), Err(e) if e.kind() == io::ErrorKind::WouldBlock),
                "closed relay reconnected without a new query"
            );
            checked_tx.send(()).unwrap();
            let mut replacement = socks_control(&listener, second.local_addr().unwrap().port());
            let (next, from) = receive(&second);
            assert_eq!(
                dns::decode_name(&next[10..], 12).unwrap().0,
                "after-control.test"
            );
            let mut answer = next[..10].to_vec();
            answer.extend_from_slice(&reply(&next[10..], &[93, 184, 216, 8]));
            second.send_to(&answer, from).unwrap();
            assert_eq!(replacement.read(&mut [0]).unwrap(), 0);
            assert!(matches!(listener.accept(), Err(e) if e.kind() == io::ErrorKind::WouldBlock));
        });
        let server =
            DnsServer::parse(&format!("udp://{}#proxy=hop", direct.local_addr().unwrap())).unwrap();
        let mut owner = proxy_resolver(server.clone(), node, "127.0.0.1");
        let query = dns::query_a(0x3535, "control-reconnect.test").unwrap();
        let started = Instant::now();
        let result = match mode {
            "host" => owner
                .resolve("control-reconnect.test", &a_only(), 0)
                .map(|_| ()),
            "raw" => owner.resolve_wire(&query, 0).map(|_| ()),
            "legacy" => owner
                .exchange_pooled(
                    &server,
                    &query,
                    0,
                    Instant::now() + crate::testscale::dur_secs(2),
                )
                .map(|_| ())
                .map_err(|e| e.to_string()),
            _ => {
                let mut deadline = Instant::now() + crate::testscale::dur_secs(2);
                owner
                    .exchange_native_compat(
                        &[super::super::native_compat::Request {
                            server: &server,
                            qtype: 1,
                            wire: Arc::from(query),
                        }],
                        0,
                        &mut deadline,
                        |_, _, _, answer, _| Ok(Some(answer)),
                    )
                    .and_then(|(answer, error)| {
                        answer
                            .map(|answer| {
                                assert_eq!(&answer[answer.len() - 4..], &[93, 184, 216, 8]);
                            })
                            .ok_or(error)
                    })
            }
        };
        let elapsed = started.elapsed();
        finished_tx.send(()).unwrap();
        checked_rx
            .recv_timeout(crate::testscale::dur_secs(2))
            .unwrap();
        let next = owner.resolve("after-control.test", &a_only(), 0);
        drop(owner);
        worker.join().unwrap();
        assert!(result.is_err(), "{mode} replayed an already accepted query");
        if mode == "host" || mode == "raw" {
            assert!(
                elapsed >= Duration::from_secs(6),
                "native query skipped its final clock tick"
            );
        }
        assert_eq!(next.unwrap().ip4, Some(Ipv4Addr::new(93, 184, 216, 8)));
        direct.set_nonblocking(true).unwrap();
        assert!(
            matches!(direct.recv_from(&mut [0; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock)
        );
    }
}

#[test]
fn pooled_control_close_is_observed_before_a_new_dns_payload_is_sent() {
    let listener = TcpListener::bind("127.0.0.1:0").unwrap();
    let node = listener.local_addr().unwrap();
    let first = udp();
    let first_peer = first.try_clone().unwrap();
    let second = udp();
    let direct = udp();
    let (close_tx, close_rx) = mpsc::channel();
    let (closed_tx, closed_rx) = mpsc::channel();
    let worker = thread::spawn(move || {
        let control = socks_control(&listener, first_peer.local_addr().unwrap().port());
        let (query, from) = receive(&first_peer);
        let mut answer = query[..10].to_vec();
        answer.extend_from_slice(&reply(&query[10..], &[93, 184, 216, 7]));
        first_peer.send_to(&answer, from).unwrap();
        close_rx
            .recv_timeout(crate::testscale::dur_secs(2))
            .unwrap();
        control.shutdown(std::net::Shutdown::Both).unwrap();
        drop(control);
        closed_tx.send(()).unwrap();
        let mut replacement = socks_control(&listener, second.local_addr().unwrap().port());
        let (query, from) = receive(&second);
        let mut answer = query[..10].to_vec();
        answer.extend_from_slice(&reply(&query[10..], &[93, 184, 216, 8]));
        second.send_to(&answer, from).unwrap();
        assert_eq!(replacement.read(&mut [0]).unwrap(), 0);
    });
    let server =
        DnsServer::parse(&format!("udp://{}#proxy=hop", direct.local_addr().unwrap())).unwrap();
    let mut owner = proxy_resolver(server, node, "127.0.0.1");
    assert_eq!(
        owner
            .resolve("first-control.test", &a_only(), 0)
            .unwrap()
            .ip4,
        Some(Ipv4Addr::new(93, 184, 216, 7))
    );
    close_tx.send(()).unwrap();
    closed_rx
        .recv_timeout(crate::testscale::dur_secs(2))
        .unwrap();
    let result = owner.resolve("next-control.test", &a_only(), 0);
    drop(owner);
    worker.join().unwrap();
    assert_eq!(result.unwrap().ip4, Some(Ipv4Addr::new(93, 184, 216, 8)));
    first.set_nonblocking(true).unwrap();
    assert!(
        matches!(first.recv_from(&mut [0; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock),
        "expired endpoint saw another payload"
    );
}

#[test]
fn truncated_proxy_dns_never_opens_a_direct_fallback() {
    let direct = udp();
    let tcp = TcpListener::bind(direct.local_addr().unwrap()).unwrap();
    tcp.set_nonblocking(true).unwrap();
    let (node, _, worker) = socks_dns_peer(1, true);
    let server =
        DnsServer::parse(&format!("udp://{}#proxy=hop", direct.local_addr().unwrap())).unwrap();
    let mut resolver = proxy_resolver(server, node, "127.0.0.1");
    let query = dns::query_a(0x3535, "tc-proxy.test").unwrap();
    let answer = resolver.resolve_wire(&query, 0).unwrap();
    assert!(dns::parse(&answer).unwrap().truncated);
    assert_eq!(&answer[..2], &0x3535u16.to_be_bytes());
    drop(resolver);
    worker.join().unwrap();
    direct.set_nonblocking(true).unwrap();
    assert!(
        matches!(direct.recv_from(&mut [0u8; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock)
    );
    assert!(
        matches!(tcp.accept(), Err(e) if e.kind() == io::ErrorKind::WouldBlock),
        "TC bypassed the proxy"
    );
}

#[test]
fn failed_valid_proxy_does_not_fall_through_to_direct_dns() {
    let direct = udp();
    let tcp = TcpListener::bind(direct.local_addr().unwrap()).unwrap();
    tcp.set_nonblocking(true).unwrap();
    let closed = TcpListener::bind("127.0.0.1:0").unwrap();
    let node = closed.local_addr().unwrap();
    drop(closed);
    let server =
        DnsServer::parse(&format!("udp://{}#proxy=hop", direct.local_addr().unwrap())).unwrap();
    let mut resolver = proxy_resolver(server.clone(), node, "127.0.0.1");
    assert!(resolver.resolve("failed-proxy.test", &a_only(), 0).is_err());
    let query = dns::query_a(3, "failed-proxy.test").unwrap();
    assert!(resolver.exchange_stream_raw(&server, &query, 3).is_err());
    direct.set_nonblocking(true).unwrap();
    assert!(
        matches!(direct.recv_from(&mut [0u8; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock)
    );
    assert!(matches!(tcp.accept(), Err(e) if e.kind() == io::ErrorKind::WouldBlock));
}

#[test]
fn proxied_dns_has_no_plain_udp_retry_ticks() {
    let direct = udp();
    let (node, seen, worker) = socks_dns_peer(0, false);
    let server =
        DnsServer::parse(&format!("udp://{}#proxy=hop", direct.local_addr().unwrap())).unwrap();
    let mut resolver = proxy_resolver(server, node, "127.0.0.1");
    assert!(resolver.resolve("silent-proxy.test", &a_only(), 0).is_err());
    drop(resolver);
    worker.join().unwrap();
    assert_eq!(
        seen.lock().unwrap().len(),
        1,
        "the relay query was retransmitted as raw UDP"
    );
    direct.set_nonblocking(true).unwrap();
    assert!(
        matches!(direct.recv_from(&mut [0u8; 2048]), Err(e) if e.kind() == io::ErrorKind::WouldBlock)
    );
}

#[test]
fn selected_group_and_aliases_share_paths_and_apply_proxy_host_guards() {
    let path: Arc<[crate::backend::Server]> = vec![crate::backend::Server {
        kind: "Socks5".into(),
        host: "node.test".into(),
        port: 1080,
        ..Default::default()
    }]
    .into();
    let resolver = Resolver::new(Upstreams::new())
        .with_shared_proxy_paths(std::collections::HashMap::from([
            ("hop".into(), Arc::clone(&path)),
            ("alias".into(), Arc::clone(&path)),
        ]))
        .with_rules(Arc::new(
            // DNS fragments lowercase their values; rule-group keys remain
            // verbatim. Selected node names then use the uppercase index.
            crate::rules::load("[Proxy Group]\ndns-node = select, hop\n").unwrap(),
        ));
    assert!(Arc::ptr_eq(
        &resolver.proxy_paths["HOP"],
        &resolver.proxy_paths["ALIAS"]
    ));
    let server = DnsServer::parse("udp://127.0.0.1:53#proxy=DNS-NODE").unwrap();
    assert!(resolver.proxy_over_host(&server, "node.test"));
    assert!(!resolver.proxy_over_host(&server, "other.test"));
    let mut direct = server.clone();
    direct.is_direct = true;
    assert!(resolver.effective_proxy(&direct).is_none());
    assert!(resolver
        .effective_proxy(&DnsServer::parse("udp://127.0.0.1:53#proxy=missing").unwrap())
        .is_none());

    let current = Resolver::new(Upstreams::new())
        .with_shared_proxy_paths(std::collections::HashMap::from([("PROXY".into(), path)]));
    assert_eq!(
        current
            .effective_proxy(&DnsServer::parse("udp://127.0.0.1:53#proxy=missing").unwrap())
            .as_deref(),
        Some("PROXY")
    );
    for builtin in ["direct", "REJECT", "reject-drop", ""] {
        assert!(current
            .effective_proxy(
                &DnsServer::parse(&format!("udp://127.0.0.1:53#proxy={builtin}")).unwrap()
            )
            .is_none());
    }
}
