//! MASQUE unit tests — each case names the PacketTunnel function it clones.

use super::*;

fn srv() -> Server {
    let mut s = Server::default();
    s.host = "127.0.0.1".into();
    s.port = 443;
    s
}

fn b64(data: &[u8]) -> String {
    const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    let mut out = String::new();
    for c in data.chunks(3) {
        let n = c.len();
        let v = (c[0] as u32) << 16
            | (if n > 1 { c[1] as u32 } else { 0 }) << 8
            | (if n > 2 { c[2] as u32 } else { 0 });
        out.push(T[(v >> 18) as usize & 63] as char);
        out.push(T[(v >> 12) as usize & 63] as char);
        out.push(if n > 1 {
            T[(v >> 6) as usize & 63] as char
        } else {
            '='
        });
        out.push(if n > 2 {
            T[v as usize & 63] as char
        } else {
            '='
        });
    }
    out
}

fn v4_packet(ttl: u8) -> Vec<u8> {
    let mut p = vec![0u8; 20];
    p[0] = 0x45;
    p[2..4].copy_from_slice(&20u16.to_be_bytes());
    p[8] = ttl;
    p[12..16].copy_from_slice(&[10, 0, 0, 1]);
    p[16..20].copy_from_slice(&[10, 0, 0, 2]);
    let sum = ipv4_checksum(&p);
    p[10..12].copy_from_slice(&sum.to_be_bytes());
    p
}

fn v6_packet(hl: u8) -> Vec<u8> {
    let mut p = vec![0u8; 40];
    p[0] = 0x60;
    p[7] = hl;
    p
}

struct CapsuleCarrier {
    wire: std::io::Cursor<Vec<u8>>,
    read_limit: usize,
    eof: bool,
    killed: Arc<AtomicBool>,
    fail_flush: Arc<AtomicBool>,
}

impl Read for CapsuleCarrier {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if self.wire.position() == self.wire.get_ref().len() as u64 && !self.eof {
            return Err(would_block());
        }
        let n = out.len().min(self.read_limit);
        self.wire.read(&mut out[..n])
    }
}

impl Write for CapsuleCarrier {
    fn write(&mut self, bytes: &[u8]) -> io::Result<usize> {
        Ok(bytes.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        if self.fail_flush.load(Ordering::Relaxed) {
            Err(io::ErrorKind::BrokenPipe.into())
        } else {
            Ok(())
        }
    }
}

impl Stream for CapsuleCarrier {
    // This scripted carrier never waits for input or write capacity.
    fn set_nonblocking(&self, _: bool) -> io::Result<()> {
        Ok(())
    }
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(io::ErrorKind::Unsupported.into())
    }
    fn kill(&self) -> io::Result<()> {
        self.killed.store(true, Ordering::Relaxed);
        Ok(())
    }
}

fn capsule_device(
    chunks: &[&[u8]],
    end: bool,
    read_limit: usize,
) -> (H2Dev, Arc<AtomicBool>, Arc<AtomicBool>) {
    let killed = Arc::new(AtomicBool::new(false));
    let fail_flush = Arc::new(AtomicBool::new(false));
    let mut wire = h2wire::frame(
        h2wire::HEADERS,
        h2wire::FLAG_END_HEADERS,
        1,
        &h2wire::hpack::encode(&[(":status", "200")]),
    );
    for chunk in chunks {
        wire.extend_from_slice(&h2wire::frame(h2wire::DATA, 0, 1, chunk));
    }
    if end {
        wire.extend_from_slice(&h2wire::frame(
            h2wire::DATA,
            h2wire::FLAG_END_STREAM,
            1,
            &[],
        ));
    }
    let carrier = CapsuleCarrier {
        wire: std::io::Cursor::new(wire),
        read_limit,
        eof: end,
        killed: Arc::clone(&killed),
        fail_flush: Arc::clone(&fail_flush),
    };
    let h2 = h2wire::Session::open_fields(Box::new(carrier), &[(":method", "CONNECT")]).unwrap();
    h2.set_nonblocking(true).unwrap();
    (
        H2Dev {
            h2,
            send_pending: false,
            cap: Default::default(),
            rxq: Default::default(),
            pkt: Vec::new(),
            dead: None,
        },
        killed,
        fail_flush,
    )
}

#[test]
fn masque_h2_capsule_rejects_oversize_before_collecting_body() {
    for typ in [0, 0x1234] {
        let mut header = Vec::new();
        h3::put_varint(&mut header, typ);
        h3::put_varint(&mut header, (1u64 << 62) - 1);
        let prefix = capsule_encode(0, &v4_packet(64));
        let (mut dev, killed, _) = capsule_device(&[&prefix, &header], false, 16384);
        dev.pump().unwrap();
        assert!(
            dev.dead.as_deref().is_some_and(|e| e.contains("capsule")),
            "oversized capsule stayed live"
        );
        assert!(
            killed.load(Ordering::Relaxed),
            "fatal capsule left carrier alive"
        );
        assert_eq!(
            dev.rxq.pop_front(),
            Some(v4_packet(64)),
            "valid prefix was lost"
        );
        assert!(dev.rxq.is_empty());
        let mut device = Dev::H2(dev);
        assert!(
            device.send(&v4_packet(64)).is_err(),
            "dead device accepted new data"
        );
    }
}

#[test]
fn masque_h2_capsule_rejects_truncated_header_or_body_on_fin() {
    let capsule = capsule_encode(0, &v4_packet(64));
    for partial in [&[0xc0][..], &capsule[..capsule.len() - 1]] {
        let (mut dev, killed, _) = capsule_device(&[partial], true, 1);
        dev.pump().unwrap();
        assert!(
            dev.dead
                .as_deref()
                .is_some_and(|e| e.contains("truncated capsule")),
            "{:?}",
            dev.dead
        );
        assert!(killed.load(Ordering::Relaxed));
        assert!(dev.rxq.is_empty());
    }
}

#[test]
fn masque_h2_capsule_preserves_split_and_coalesced_packets() {
    let packet = v4_packet(64);
    let mut stream = capsule_encode(0x1234, &[7; 100]);
    stream.extend_from_slice(&capsule_encode(0, &packet));
    stream.extend_from_slice(&capsule_encode(0, &v6_packet(64)));
    for split in 0..=stream.len() {
        let (mut dev, _, _) = capsule_device(&[&stream[..split], &stream[split..]], false, 16384);
        dev.pump().unwrap();
        assert!(dev.dead.is_none(), "split {split}: {:?}", dev.dead);
        assert_eq!(dev.rxq.pop_front(), Some(packet.clone()));
        assert_eq!(dev.rxq.pop_front(), Some(v6_packet(64)));
        assert!(dev.rxq.is_empty());
    }
    // Separate valid DATA frames may be coalesced by the TLS read. Their
    // aggregate size must not be mistaken for one oversized capsule.
    let mut large = v4_packet(64);
    large.resize(1400, 0x5a);
    let frame = capsule_encode(0, &large);
    let (mut dev, _, _) = capsule_device(&[&frame, &frame], false, 16384);
    dev.pump().unwrap();
    assert!(dev.dead.is_none());
    assert_eq!(dev.rxq.pop_front(), Some(large.clone()));
    assert_eq!(dev.rxq.pop_front(), Some(large));
}

#[test]
fn masque_h2_capsule_flush_failure_is_terminal() {
    let (mut dev, killed, fail_flush) = capsule_device(&[], false, 16384);
    fail_flush.store(true, Ordering::Relaxed);
    dev.pump().unwrap();
    assert!(dev.dead.is_some(), "fatal flush was ignored");
    assert!(killed.load(Ordering::Relaxed));
}

#[test]
fn capsule_roundtrip() {
    // `masque_capsule_encode` — varint type + varint len + payload.
    let c = capsule_encode(0, &[1, 2, 3]);
    assert_eq!(c, vec![0x00, 0x03, 1, 2, 3]);
    let c = capsule_encode(3, &[0u8; 64]);
    assert_eq!(c[0], 0x03);
    assert_eq!(c[1], 0x40); // 64 = 2-byte varint marker 0b01
    assert_eq!(c[2], 0x40);
    let mut buf = c.clone();
    let (t, p) = capsule_take(&mut buf).unwrap();
    assert_eq!((t, p.len()), (3, 64));
    assert!(buf.is_empty());
}

#[test]
fn masque_h2_capsule_send_ownership_survives_write_and_flush_backpressure() {
    for allowance in [0, 7, usize::MAX] {
        let (io, carrier) = crate::io_util::buffered_probe::carrier();
        let h2 = h2wire::Session::open_fields(io, &[(":method", "CONNECT")]).unwrap();
        h2.set_nonblocking(true).unwrap();
        let mut dev = H2Dev {
            h2,
            send_pending: false,
            cap: Default::default(),
            rxq: Default::default(),
            pkt: Vec::new(),
            dead: None,
        };
        {
            let mut state = carrier.lock().unwrap();
            state.delivered.clear();
            state.staged.clear();
            state.allowance = allowance;
            state.flush_allowed = false;
        }
        let first = v4_packet(64);
        let second = v4_packet(63);
        assert!(
            dev.send_ip(&first).is_ok(),
            "an accepted capsule must not ask Net to retry it"
        );
        for _ in 0..64 {
            assert_eq!(
                dev.send_ip(&second).unwrap_err().kind(),
                io::ErrorKind::WouldBlock
            );
        }
        assert!(dev.dead.is_none(), "ordinary pressure killed the session");
        {
            let mut state = carrier.lock().unwrap();
            state.allowance = usize::MAX;
            state.flush_allowed = true;
        }
        dev.pump().unwrap();
        dev.send_ip(&second).unwrap();
        let wire = carrier.lock().unwrap().wire();
        let mut input = std::io::Cursor::new(wire.as_slice());
        for packet in [first, second] {
            let (typ, _, sid, body) = h2wire::read_frame(&mut input).unwrap();
            assert_eq!((typ, sid), (h2wire::DATA, 1));
            assert_eq!(body, capsule_encode(0, &packet));
        }
        assert_eq!(
            input.position(),
            wire.len() as u64,
            "extra or duplicated capsule"
        );
    }
}

#[test]
fn masque_h2_capsule_zero_window_accepts_only_one_pending_packet() {
    let (mut dev, _, _) = capsule_device(&[], false, 16384);
    dev.pump().unwrap();
    dev.h2
        .feed(&h2wire::frame(h2wire::SETTINGS, 0, 0, &[0, 4, 0, 0, 0, 0]))
        .unwrap();
    let packet = v4_packet(64);
    dev.send_ip(&packet).unwrap();
    assert!(dev.send_pending);
    assert!(
        !dev.h2.wants_write(),
        "zero window must not request POLLOUT"
    );
    for _ in 0..64 {
        assert_eq!(
            dev.send_ip(&packet).unwrap_err().kind(),
            io::ErrorKind::WouldBlock
        );
    }
    dev.h2
        .feed(&h2wire::frame(
            h2wire::WINDOW_UPDATE,
            0,
            1,
            &65535u32.to_be_bytes(),
        ))
        .unwrap();
    dev.pump().unwrap();
    assert!(!dev.send_pending);
    dev.send_ip(&packet).unwrap();
    assert!(!dev.send_pending);
    assert!(dev.dead.is_none());
}

#[test]
fn capsule_incremental() {
    // `sub_100448A1C` — partial capsules hold; residue keeps.
    let c = capsule_encode(0, &v4_packet(64));
    let mut buf = c[..5].to_vec();
    assert!(capsule_take(&mut buf).is_none());
    assert_eq!(buf.len(), 5);
    buf.extend_from_slice(&c[5..]);
    let (t, p) = capsule_take(&mut buf).unwrap();
    assert_eq!(t, 0);
    assert_eq!(p, v4_packet(64));
}

#[test]
fn capsule_multi() {
    let mut buf = capsule_encode(0, &[0x45; 20]);
    buf.extend_from_slice(&capsule_encode(3, &[9; 4]));
    let a = capsule_take(&mut buf).unwrap();
    let b = capsule_take(&mut buf).unwrap();
    assert_eq!((a.0, a.1.len()), (0, 20));
    assert_eq!((b.0, b.1.len()), (3, 4));
    assert!(capsule_take(&mut buf).is_none());
}

#[test]
fn route_capsule_bytes() {
    // `masque_h3_advertise_default_routes` — exact 46-byte capsule.
    let c = route_advertisement_capsule();
    let mut expect = vec![0x03, 0x2c, 0x04];
    expect.extend_from_slice(&[0, 0, 0, 0]);
    expect.extend_from_slice(&[255, 255, 255, 255]);
    expect.push(0);
    expect.push(6);
    expect.extend_from_slice(&[0u8; 16]);
    expect.extend_from_slice(&[0xffu8; 16]);
    expect.push(0);
    assert_eq!(c, expect);
}

#[test]
fn ip_valid_matrix() {
    // `masque_ip_is_valid_packet`.
    assert!(valid_ip_packet(&v4_packet(64)));
    assert!(valid_ip_packet(&v6_packet(64)));
    let mut bad4 = v4_packet(64);
    bad4[0] = 0x44; // ihl 4 < 20 bytes of header
    assert!(!valid_ip_packet(&bad4));
    let mut bad4b = v4_packet(64);
    bad4b[0] = 0x4f; // ihl 60 > pkt len
    assert!(!valid_ip_packet(&bad4b));
    assert!(!valid_ip_packet(&v4_packet(64)[..19])); // len < 20
    assert!(!valid_ip_packet(&v6_packet(64)[..39])); // len < 40
    let mut bad6 = v6_packet(64);
    bad6[0] = 0x70; // version 7
    assert!(!valid_ip_packet(&bad6));
    assert!(!valid_ip_packet(&[]));
    assert!(!valid_ip_packet(&[0x00; 60]));
}

#[test]
fn prepare_outbound_v4() {
    // `masque_ip_prepare_outbound` — ttl-- and checksum rewritten.
    let mut p = v4_packet(64);
    let old_sum = u16::from_be_bytes([p[10], p[11]]);
    prepare_outbound(&mut p).unwrap();
    assert_eq!(p[8], 63);
    let new_sum = u16::from_be_bytes([p[10], p[11]]);
    assert_ne!(new_sum, old_sum);
    // Header checksum must validate to zero over the header.
    let mut h = p[..20].to_vec();
    h[10] = 0;
    h[11] = 0;
    assert_eq!(ipv4_checksum(&h), new_sum);
}

#[test]
fn prepare_outbound_v6_and_reject() {
    let mut p = v6_packet(2);
    prepare_outbound(&mut p).unwrap();
    assert_eq!(p[7], 1);
    // TTL/hop-limit < 2 rejected.
    let mut p = v6_packet(1);
    assert!(prepare_outbound(&mut p).is_err());
    let mut p = v4_packet(1);
    assert!(prepare_outbound(&mut p).is_err());
    let mut p = vec![0x00; 40];
    assert!(prepare_outbound(&mut p).is_err());
}

#[test]
fn h3_datagram_layout() {
    // `masque_quic_send_datagram` — varint(sid.index()) || varint(0) || pkt.
    // Client bidi stream 0 -> index 0 -> two zero bytes of prefix.
    let sid = StreamId::new(quinn_proto::Side::Client, quinn_proto::Dir::Bi, 0);
    let pkt = v4_packet(64);
    let d = h3_datagram(sid, &pkt);
    assert_eq!(&d[..2], &[0x00, 0x00]);
    assert_eq!(&d[2..], pkt.as_slice());
    // `sub_100449DF8` — decode only accepts the connect stream's qsid.
    assert_eq!(h3_datagram_decode(sid, &d).unwrap(), pkt.as_slice());
    let other = StreamId::new(quinn_proto::Side::Client, quinn_proto::Dir::Bi, 1);
    assert!(h3_datagram_decode(other, &d).is_none());
    // Context != 0 rejected.
    let mut bad = vec![0x00, 0x01];
    bad.extend_from_slice(&pkt);
    assert!(h3_datagram_decode(sid, &bad).is_none());
    // Invalid IP rejected.
    let mut bad = vec![0x00, 0x00];
    bad.extend_from_slice(&[0xde; 8]);
    assert!(h3_datagram_decode(sid, &bad).is_none());
    // Truncated header rejected.
    assert!(h3_datagram_decode(sid, &[0x00]).is_none());
}

#[test]
fn h3_connect_block() {
    // `masque_h3_submit_connect` — the exact seven header fields.
    let block = qpack::encode_block(&[
        (":method", "CONNECT"),
        (":scheme", "https"),
        (":authority", "cloudflareaccess.com"),
        (":path", "/"),
        (":protocol", "cf-connect-ip"),
        ("capsule-protocol", "?1"),
        ("user-agent", ""),
    ]);
    let mut dec = qpack::Decoder::new();
    let fields = dec.decode_block(&block).unwrap();
    let names: Vec<&str> = fields.iter().map(|(n, _)| n.as_str()).collect();
    assert_eq!(
        names,
        [
            ":method",
            ":scheme",
            ":authority",
            ":path",
            ":protocol",
            "capsule-protocol",
            "user-agent"
        ]
    );
    let get = |n: &str| fields.iter().find(|(f, _)| f == n).unwrap().1.clone();
    assert_eq!(get(":protocol"), "cf-connect-ip");
    assert_eq!(get("capsule-protocol"), "?1");
    assert_eq!(get(":method"), "CONNECT");
}

#[test]
fn h3_native_settings_enable_datagrams_with_zero_dynamic_capacity() {
    let settings = h3::parse_settings(&masque_h3_settings());
    assert_eq!(
        settings,
        vec![(6, (1u64 << 62) - 1), (1, 0), (7, 0), (0x33, 1), (8, 1)]
    );
    let mut decoder = qpack::Decoder::with_max_capacity(0);
    assert!(decoder.feed_encoder(&[0x21]).is_err());
    assert!(decoder.field_prefix(&[2, 0]).is_err());
    assert!(decoder.decode_block(&[0, 0, 0xd9]).is_ok());
}

#[test]
fn uri_split_cases() {
    assert_eq!(
        uri_split("https://cloudflareaccess.com"),
        ("cloudflareaccess.com".to_string(), "/".to_string())
    );
    assert_eq!(
        uri_split("https://example.com/ip/path"),
        ("example.com".to_string(), "/ip/path".to_string())
    );
    assert_eq!(
        uri_split("https://example.com:8443/x"),
        ("example.com:8443".to_string(), "/x".to_string())
    );
    assert_eq!(
        uri_split(""),
        ("cloudflareaccess.com".to_string(), "/".to_string())
    );
    assert_eq!(
        uri_split("hostonly"),
        ("hostonly".to_string(), "/".to_string())
    );
}

#[test]
fn h2_authority_cases() {
    // `sub_1004484DC` — port appended only when absent.
    assert_eq!(h2_authority("example.com", 443), "example.com:443");
    assert_eq!(h2_authority("example.com:8443", 443), "example.com:8443");
    assert_eq!(h2_authority("[2001:db8::1]", 443), "[2001:db8::1]:443");
    assert_eq!(
        h2_authority("[2001:db8::1]:8443", 443),
        "[2001:db8::1]:8443"
    );
    assert_eq!(h2_authority("2001:db8::1", 443), "2001:db8::1");
}

#[test]
fn key64_decode() {
    let der = b"\x30\x82\x01\x02rawder";
    assert_eq!(decode_key64(&b64(der)).unwrap(), der);
    // base64url fallback: [fb ff fe fd] -> "-__-_Q" (std form "+//+/Q==").
    let raw = [0xfb, 0xff, 0xfe, 0xfd];
    assert_eq!(decode_key64("-__-_Q").unwrap(), raw);
    assert_eq!(decode_key64("+//+/Q==").unwrap(), raw);
    assert!(decode_key64("!!!").is_none());
    assert!(decode_key64("").is_none());
    assert!(decode_key64("   ").is_none());
}

#[test]
fn cfg_defaults() {
    let s = srv();
    let c = cfg_from(&s);
    // No private key -> "invalid private key" (masque_session_new aborts).
    assert!(c.is_err());
    let mut s = srv();
    s.private_key = b64(b"\x30\x01\x01"); // decodes (even if unusable later)
    let c = cfg_from(&s).unwrap();
    assert!(!c.h2);
    assert_eq!(c.sni, DEFAULT_SNI);
    assert_eq!(c.authority, "cloudflareaccess.com");
    assert_eq!(c.path, "/");
    assert_eq!(c.keepalive_s, 15); // 0 -> 15
    assert_eq!(c.link_mtu, LINK_MTU); // mtu 0 -> 1280
    assert_eq!(c.cc, "cubic");
    assert!(c.pin.is_none());
}

#[test]
fn cfg_clamps_and_modes() {
    let mut s = srv();
    s.private_key = b64(b"\x30\x01\x01");
    // mtu > 1280 -> 1280; mtu in-range kept.
    s.mtu = 1400;
    assert_eq!(cfg_from(&s).unwrap().link_mtu, 1280);
    s.mtu = 1200;
    assert_eq!(cfg_from(&s).unwrap().link_mtu, 1200);
    // keepalive < 10 -> 10.
    s.keepalive = 3;
    assert_eq!(cfg_from(&s).unwrap().keepalive_s, 10);
    // off/nosni/case -> default sni.
    for peer in ["off", "NOSNI", "Off"] {
        s.peer = peer.into();
        assert_eq!(cfg_from(&s).unwrap().sni, DEFAULT_SNI);
    }
    s.peer = "real.example".into();
    assert_eq!(cfg_from(&s).unwrap().sni, "real.example");
    // proto mapping.
    for (p, want) in [
        ("reno", "reno"),
        ("cubic", "cubic"),
        ("bbr", "bbr"),
        ("brutal", "bbr"),
        ("", "cubic"),
    ] {
        s.proto = p.into();
        assert_eq!(cfg_from(&s).unwrap().cc, want);
    }
    // h2 transport select.
    s.h2 = true;
    assert!(cfg_from(&s).unwrap().h2);
    // pin: publicKey DER b64; allowInsecure drops it.
    s.public_key = b64(b"\x30\x82spki");
    assert_eq!(cfg_from(&s).unwrap().pin.unwrap(), b"\x30\x82spki");
    s.allow_insecure = true;
    assert!(cfg_from(&s).unwrap().pin.is_none());
}

#[test]
fn spki_of_cert_extracts() {
    // Build a cert-shaped DER and pull the SPKI back out.
    let spki = der_seq(&[&der_seq(&[&der_oid(OID_ED25519)]), &der_bits(&[0xaa; 32])]);
    let name = der_seq(&[&der_tlv(
        0x31,
        &der_seq(&[&der_oid(OID_CN), &der_utf8("x")]),
    )]);
    let tbs = der_seq(&[
        &der_exp0(&der_int_be(&[2])),
        &der_int_be(&[1]),
        &der_seq(&[&der_oid(OID_ED25519)]),
        &name,
        &der_seq(&[
            &der_utc(std::time::UNIX_EPOCH),
            &der_utc(std::time::UNIX_EPOCH),
        ]),
        &name,
        &spki,
    ]);
    let cert = der_seq(&[
        &tbs,
        &der_seq(&[&der_oid(OID_ED25519)]),
        &der_bits(&[0x11; 64]),
    ]);
    assert_eq!(spki_of_cert(&cert).unwrap(), spki);
    assert!(spki_of_cert(&[0x30, 0x00]).is_none());
    assert!(spki_of_cert(&[]).is_none());
}

#[test]
fn self_signed_ed25519_roundtrip() {
    // Generate a real Ed25519 key, run the masque cert build, and verify the
    // signature over the TBS with ring — the whole `masque_tls_init` path.
    let rng = ring::rand::SystemRandom::new();
    let pkcs8 = ring::signature::Ed25519KeyPair::generate_pkcs8(&rng).unwrap();
    let key = parse_private_key_der(pkcs8.as_ref()).unwrap();
    let cert = self_signed_cert(&key).unwrap();
    // SPKI inside the cert equals the key's own SPKI.
    let spki = spki_of_cert(&cert).unwrap();
    assert_eq!(spki, spki_der(&key));
    // CN=masque-client present (UTF8String body).
    assert!(cert.windows(13).any(|w| w == b"masque-client"));
    // Signature verifies: cert = {tbs, alg, bits}; sig over tbs with pub.
    fn tlv(b: &[u8]) -> (usize, usize) {
        let mut len = b[1] as usize;
        let mut hl = 2;
        if len & 0x80 != 0 {
            let n = len & 0x7f;
            len = 0;
            for i in 0..n {
                len = (len << 8) | b[2 + i] as usize;
            }
            hl += n;
        }
        (hl, len)
    }
    let (hl, len) = tlv(&cert);
    let body = &cert[hl..hl + len];
    let (hl1, len1) = tlv(body);
    let tbs = &body[..hl1 + len1];
    let rest = &body[hl1 + len1..];
    let (hl2, len2) = tlv(rest);
    let sig_tlv = &rest[hl2 + len2..];
    let (hl3, len3) = tlv(sig_tlv);
    let sig = &sig_tlv[hl3 + 1..hl3 + len3]; // skip bitstring unused-bits byte
                                             // Ed25519 pub key = last 32 bytes of the SPKI bitstring.
    let (sh, sl) = tlv(&spki);
    let spki_body = &spki[sh..sh + sl];
    let (_ah, al) = tlv(spki_body);
    let bits_tlv = &spki_body[_ah + al..];
    let (bh, bl) = tlv(bits_tlv);
    let pubkey = &bits_tlv[bh + 1..bh + bl];
    ring::signature::UnparsedPublicKey::new(&ring::signature::ED25519, pubkey)
        .verify(tbs, sig)
        .unwrap();
    // `key_der_variant` must classify the PKCS8 input correctly.
    assert!(key_der_variant(pkcs8.as_ref()).is_ok());
}

#[test]
fn spki_pin_verifier() {
    use rustls::client::danger::ServerCertVerifier;
    let spki = der_seq(&[&der_seq(&[&der_oid(OID_ED25519)]), &der_bits(&[0xaa; 32])]);
    let name = der_seq(&[&der_tlv(
        0x31,
        &der_seq(&[&der_oid(OID_CN), &der_utf8("x")]),
    )]);
    let tbs = der_seq(&[
        &der_exp0(&der_int_be(&[2])),
        &der_int_be(&[1]),
        &der_seq(&[&der_oid(OID_ED25519)]),
        &name,
        &der_seq(&[
            &der_utc(std::time::UNIX_EPOCH),
            &der_utc(std::time::UNIX_EPOCH),
        ]),
        &name,
        &spki,
    ]);
    let cert = der_seq(&[
        &tbs,
        &der_seq(&[&der_oid(OID_ED25519)]),
        &der_bits(&[0x11; 64]),
    ]);
    let cert = CertificateDer::from(cert);
    let name = ServerName::try_from("example.com").unwrap();
    // No pin -> accept anything.
    let v = SpkiPin { pin: None };
    assert!(v
        .verify_server_cert(&cert, &[], &name, &[], UnixTime::now())
        .is_ok());
    // Matching pin -> accept.
    let v = SpkiPin {
        pin: Some(spki.clone()),
    };
    assert!(v
        .verify_server_cert(&cert, &[], &name, &[], UnixTime::now())
        .is_ok());
    // Mismatch -> reject.
    let v = SpkiPin {
        pin: Some(vec![0xde; 8]),
    };
    assert!(v
        .verify_server_cert(&cert, &[], &name, &[], UnixTime::now())
        .is_err());
}

#[test]
fn h2_capsule_send_shape() {
    // `masque_h2_send_ip` — capsule(0, pkt) is the DATA payload.
    let pkt = v4_packet(64);
    let c = capsule_encode(0, &pkt);
    assert_eq!(c[0], 0x00);
    let mut buf = c;
    let (t, p) = capsule_take(&mut buf).unwrap();
    assert_eq!(t, 0);
    assert_eq!(p, pkt);
}

#[test]
fn backend_rejects_empty() {
    // `masque_session_new` aborts on missing host/port.
    let s = Server::default();
    assert!(new(&s).is_err());
    assert!(new(&srv()).is_ok());
}

#[test]
fn der_int_minimal() {
    // DER INTEGER emit: leading-zero trim + sign pad.
    assert_eq!(der_int_be(&[0x00, 0x80]), vec![0x02, 0x02, 0x00, 0x80]);
    assert_eq!(der_int_be(&[0x00, 0x7f]), vec![0x02, 0x01, 0x7f]);
    assert_eq!(der_int_be(&[0x01]), vec![0x02, 0x01, 0x01]);
}

// ---------------------------------------------------------------------------
// Independent interop — quic-go http3 CONNECT-IP server + gVisor netstack
// (scripts/interop/main.go -masque / -masque-h2). Nothing shares our code.
// ---------------------------------------------------------------------------

mod interop {
    use super::super::{new, Server};
    use std::io::{self, Read, Write};
    use std::time::{Duration, Instant as StdInstant};

    fn b64(data: &[u8]) -> String {
        const T: &[u8] = b"ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
        let mut out = String::new();
        for c in data.chunks(3) {
            let n = c.len();
            let v = (c[0] as u32) << 16
                | (if n > 1 { c[1] as u32 } else { 0 }) << 8
                | (if n > 2 { c[2] as u32 } else { 0 });
            out.push(T[(v >> 18) as usize & 63] as char);
            out.push(T[(v >> 12) as usize & 63] as char);
            out.push(if n > 1 {
                T[(v >> 6) as usize & 63] as char
            } else {
                '='
            });
            out.push(if n > 2 {
                T[v as usize & 63] as char
            } else {
                '='
            });
        }
        out
    }

    /// The client's mandatory `privateKey` — a fresh Ed25519 PKCS8.
    fn client_key() -> String {
        let rng = ring::rand::SystemRandom::new();
        let pkcs8 = ring::signature::Ed25519KeyPair::generate_pkcs8(&rng).unwrap();
        b64(pkcs8.as_ref())
    }

    fn srv() -> Server {
        let ep = std::env::var("SHADOWCORE_MASQUE_ENDPOINT")
            .expect("set SHADOWCORE_MASQUE_ENDPOINT=host:port (interop.sh does)");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.peer = "masque.test".into();
        s.private_key = client_key();
        s.public_key = std::env::var("SHADOWCORE_MASQUE_PIN").expect("set SHADOWCORE_MASQUE_PIN");
        s.dns = std::env::var("SHADOWCORE_MASQUE_DNS").unwrap_or_default();
        s
    }

    fn srv_h2() -> Server {
        let ep = std::env::var("SHADOWCORE_MASQUE_H2_ENDPOINT")
            .expect("set SHADOWCORE_MASQUE_H2_ENDPOINT=host:port");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.peer = "masque.test".into();
        s.private_key = client_key();
        s.public_key = std::env::var("SHADOWCORE_MASQUE_PIN").expect("set SHADOWCORE_MASQUE_PIN");
        s.dns = std::env::var("SHADOWCORE_MASQUE_DNS").unwrap_or_default();
        s.h2 = true;
        s
    }

    fn read_to_marker<S: Read>(mut s: S, marker: &[u8]) -> Vec<u8> {
        let deadline = StdInstant::now() + Duration::from_secs(20);
        let mut got = Vec::new();
        let mut buf = [0u8; 4096];
        while StdInstant::now() < deadline {
            match s.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    got.extend_from_slice(&buf[..n]);
                    if got.windows(marker.len()).any(|w| w == marker) {
                        break;
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(5))
                }
                Err(e) => panic!("masque read: {e}"),
            }
        }
        got
    }

    fn udp_echo(backend: &dyn crate::backend::Backend, target: &str) {
        let (thost, tport) = target.split_once(':').expect("host:port");
        assert!(backend.udp_capable());
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-MASQUE-DGRAM";
        chan.send(MSG).expect("send");
        let deadline = StdInstant::now() + Duration::from_secs(25);
        let mut resend = StdInstant::now() + Duration::from_millis(800);
        let mut buf = [0u8; 2048];
        loop {
            match chan.recv(&mut buf) {
                Ok(n) => {
                    assert_eq!(&buf[..n], MSG);
                    break;
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    assert!(StdInstant::now() < deadline, "no datagram by deadline");
                    if StdInstant::now() > resend {
                        let _ = chan.send(MSG);
                        resend = StdInstant::now() + Duration::from_millis(800);
                    }
                    std::thread::sleep(Duration::from_millis(15));
                }
                Err(e) => panic!("masque udp recv: {e}"),
            }
        }
    }

    /// H3 extended CONNECT -> datagrams -> TCP through netstack.
    #[test]
    #[ignore = "needs the quic-go peer: scripts/interop.sh"]
    fn masque_h3_tcp() {
        let s = srv();
        let target =
            std::env::var("SHADOWCORE_MASQUE_TARGET").unwrap_or_else(|_| "10.66.0.1:80".into());
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial through tunnel");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: masque.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// H3 datagrams carrying UDP packets.
    #[test]
    #[ignore = "needs the quic-go peer: scripts/interop.sh"]
    fn masque_h3_udp() {
        let s = srv();
        let backend = new(&s).expect("backend");
        let target = std::env::var("SHADOWCORE_MASQUE_UDP_TARGET")
            .unwrap_or_else(|_| "10.66.0.1:15353".into());
        udp_echo(backend.as_ref(), &target);
    }

    /// DNS through the tunnel resolves the peer-side responder's name.
    #[test]
    #[ignore = "needs the quic-go peer: scripts/interop.sh"]
    fn masque_h3_dns() {
        let s = srv();
        let name =
            std::env::var("SHADOWCORE_MASQUE_DNS_NAME").unwrap_or_else(|_| "dns.test".into());
        let backend = new(&s).expect("backend");
        let target =
            std::env::var("SHADOWCORE_MASQUE_TARGET").unwrap_or_else(|_| "10.66.0.1:80".into());
        let host = target.split(':').next().unwrap().to_string();
        // dial by name -> resolve via tunnel dns -> TCP
        let _ = host;
        let mut conn = backend
            .dial(&format!("{name}:80"))
            .expect("dial by dns name through tunnel");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: x\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"));
    }

    /// 8 MiB ramp through H3 datagrams — byte-verified and timed.
    #[test]
    #[ignore = "needs the quic-go peer: scripts/interop.sh"]
    fn masque_h3_perf() {
        let s = srv();
        let target =
            std::env::var("SHADOWCORE_MASQUE_TARGET").unwrap_or_else(|_| "10.66.0.1:80".into());
        let backend = new(&s).expect("backend");
        let start = StdInstant::now();
        let mut conn = backend.dial(&target).expect("dial");
        let dial_ms = start.elapsed().as_millis();
        conn.write_all(b"GET /big HTTP/1.1\r\nHost: masque.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let deadline = StdInstant::now() + Duration::from_secs(120);
        let mut body = Vec::new();
        let mut buf = [0u8; 65536];
        let mut header_end = None;
        while StdInstant::now() < deadline && body.len() < 8 * 1024 * 1024 + 4096 {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    body.extend_from_slice(&buf[..n]);
                    if header_end.is_none() {
                        header_end = body
                            .windows(4)
                            .position(|w| w == b"\r\n\r\n")
                            .map(|i| i + 4);
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(e) => panic!("masque perf read: {e}"),
            }
        }
        let he = header_end.expect("headers");
        let data = &body[he..];
        let secs = start.elapsed().as_secs_f64();
        let ramp_ok = data.len() >= 8 * 1024 * 1024
            && data[..8 * 1024 * 1024]
                .chunks(251)
                .enumerate()
                .all(|(i, c)| {
                    c.iter()
                        .enumerate()
                        .all(|(j, &b)| b == ((i * 251 + j) % 251) as u8)
                });
        eprintln!(
            "masque h3 perf: {} bytes in {:.2}s ({:.2} MB/s, dial {}ms, ramp_ok={})",
            data.len().min(8 * 1024 * 1024),
            secs,
            data.len().min(8 * 1024 * 1024) as f64 / 1e6 / secs,
            dial_ms,
            ramp_ok
        );
        assert!(ramp_ok, "ramp mismatch ({} bytes)", data.len());
    }

    /// A wrong SPKI pin must fail the QUIC handshake — `EVP_PKEY_eq` gate.
    #[test]
    #[ignore = "needs the quic-go peer: scripts/interop.sh"]
    fn masque_h3_bad_pin() {
        let mut s = srv();
        s.public_key = b64(&[0x30u8; 91]); // valid b64, wrong SPKI
        let backend = new(&s).expect("backend");
        let target =
            std::env::var("SHADOWCORE_MASQUE_TARGET").unwrap_or_else(|_| "10.66.0.1:80".into());
        assert!(backend.dial(&target).is_err(), "bad pin must not connect");
    }

    /// A dead UDP endpoint must fail the handshake.
    #[test]
    #[ignore = "needs nothing listening on the dead endpoint"]
    fn masque_h3_dead_endpoint() {
        let mut s = srv();
        s.port = 9;
        s.public_key = String::new();
        s.allow_insecure = true;
        let backend = new(&s).expect("backend");
        assert!(
            backend.dial("10.66.0.1:80").is_err(),
            "dead endpoint must fail"
        );
    }

    /// H2 fallback — CONNECT + cf-connect-proto, capsules in DATA frames.
    #[test]
    #[ignore = "needs the h2 peer: scripts/interop.sh"]
    fn masque_h2_tcp() {
        let s = srv_h2();
        let target =
            std::env::var("SHADOWCORE_MASQUE_TARGET").unwrap_or_else(|_| "10.66.0.1:80".into());
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial through h2 tunnel");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: masque.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// H2 capsule(0) carries UDP packets.
    #[test]
    #[ignore = "needs the h2 peer: scripts/interop.sh"]
    fn masque_h2_udp() {
        let s = srv_h2();
        let backend = new(&s).expect("backend");
        let target = std::env::var("SHADOWCORE_MASQUE_UDP_TARGET")
            .unwrap_or_else(|_| "10.66.0.1:15353".into());
        udp_echo(backend.as_ref(), &target);
    }

    /// 8 MiB ramp through H2 capsules — byte-verified and timed.
    #[test]
    #[ignore = "needs the h2 peer: scripts/interop.sh"]
    fn masque_h2_perf() {
        let s = srv_h2();
        let target =
            std::env::var("SHADOWCORE_MASQUE_TARGET").unwrap_or_else(|_| "10.66.0.1:80".into());
        let backend = new(&s).expect("backend");
        let start = StdInstant::now();
        let mut conn = backend.dial(&target).expect("dial");
        let dial_ms = start.elapsed().as_millis();
        conn.write_all(b"GET /big HTTP/1.1\r\nHost: masque.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let deadline = StdInstant::now() + Duration::from_secs(120);
        let mut body = Vec::new();
        let mut buf = [0u8; 65536];
        let mut header_end = None;
        while StdInstant::now() < deadline && body.len() < 8 * 1024 * 1024 + 4096 {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    body.extend_from_slice(&buf[..n]);
                    if header_end.is_none() {
                        header_end = body
                            .windows(4)
                            .position(|w| w == b"\r\n\r\n")
                            .map(|i| i + 4);
                    }
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(e) => panic!("masque h2 perf read: {e}"),
            }
        }
        let he = header_end.expect("headers");
        let data = &body[he..];
        let secs = start.elapsed().as_secs_f64();
        let ramp_ok = data.len() >= 8 * 1024 * 1024
            && data[..8 * 1024 * 1024]
                .chunks(251)
                .enumerate()
                .all(|(i, c)| {
                    c.iter()
                        .enumerate()
                        .all(|(j, &b)| b == ((i * 251 + j) % 251) as u8)
                });
        eprintln!(
            "masque h2 perf: {} bytes in {:.2}s ({:.2} MB/s, dial {}ms, ramp_ok={})",
            data.len().min(8 * 1024 * 1024),
            secs,
            data.len().min(8 * 1024 * 1024) as f64 / 1e6 / secs,
            dial_ms,
            ramp_ok
        );
        assert!(ramp_ok, "ramp mismatch ({} bytes)", data.len());
    }
}
