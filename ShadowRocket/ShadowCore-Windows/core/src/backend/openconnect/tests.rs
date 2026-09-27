//! OpenConnect unit tests — CSTP codec, IP validation, XML promotion, the
//! auth-request emission rules, request shapes, and the HTTP reader.

use super::*;

fn cfg_auth(body: &str) -> Node {
    let xml = format!(
        "<?xml version=\"1.0\" encoding=\"UTF-8\"?><config-auth client=\"vpn\" type=\"auth-request\" aggregate-auth-version=\"2\">{body}</config-auth>"
    );
    parse_xml(xml.as_bytes()).expect("xml parses")
}

#[test]
fn cstp_frame_layout() {
    let f = cstp_frame(0, b"PACKET");
    // `*(_DWORD*)hdr = 21386323` little-endian = "STF\x01"; len BE at [4..6],
    // type at [6], reserved [7] = 0 — then the payload verbatim.
    assert_eq!(&f[..8], b"STF\x01\x00\x06\x00\x00");
    assert_eq!(&f[8..], b"PACKET");
    let empty = cstp_frame(7, &[]);
    assert_eq!(&empty, b"STF\x01\x00\x00\x07\x00");
}

#[test]
fn cstp_max_payload_accepted() {
    // `v8 >> 16` bails — 0xFFFF is the largest frameable payload.
    let p = vec![0u8; 0xffff];
    let f = cstp_frame(0, &p);
    assert_eq!(f.len(), 8 + 0xffff);
    assert_eq!(&f[4..6], &[0xff, 0xff]);
}

#[test]
fn ip_validation_matches_binary() {
    // IPv4 TCP: ihl 20 + tcp 20 = 40 minimum.
    let mut tcp = vec![0u8; 40];
    tcp[0] = 0x45;
    tcp[9] = 6;
    assert!(valid_ip_packet(&tcp));
    tcp.truncate(39);
    assert!(!valid_ip_packet(&tcp));
    // IPv4 UDP: ihl 20 + udp 8 = 28.
    let mut udp = vec![0u8; 28];
    udp[0] = 0x45;
    udp[9] = 17;
    assert!(valid_ip_packet(&udp));
    udp.truncate(27);
    assert!(!valid_ip_packet(&udp));
    // IPv4 other protocol needs only a sane header.
    let mut icmp = vec![0u8; 20];
    icmp[0] = 0x45;
    icmp[9] = 1;
    assert!(valid_ip_packet(&icmp));
    // Truncated v4 header rejected.
    assert!(!valid_ip_packet(&icmp[..19]));
    // IPv6 TCP: strictly > 59.
    let mut v6 = vec![0u8; 60];
    v6[0] = 0x60;
    v6[6] = 6;
    assert!(valid_ip_packet(&v6));
    assert!(!valid_ip_packet(&v6[..59]));
    // IPv6 UDP: strictly > 47.
    v6[6] = 17;
    assert!(valid_ip_packet(&v6[..48]));
    assert!(!valid_ip_packet(&v6[..47]));
    // IPv6 other: ≥ 40 suffices.
    v6[6] = 58;
    assert!(valid_ip_packet(&v6[..40]));
    assert!(!valid_ip_packet(&v6[..39]));
    // Empty + unknown version rejected.
    assert!(!valid_ip_packet(&[]));
    let bad_ver = vec![0x50u8; 60];
    assert!(!valid_ip_packet(&bad_ver));
}

#[test]
fn xml_dom_and_dict_semantics() {
    let doc = cfg_auth(
        "<auth><form><input name=\"username\"/><input name=\"password\"/></form></auth>\
         <opaque is-for=\"sg\"><tunnel-group>grp</tunnel-group></opaque>\
         <session-token>tok123</session-token>",
    );
    assert_eq!(doc.attr("type"), Some("auth-request"));
    // `config-auth/session-token` as a bare string (lone text → _text value).
    assert_eq!(doc.value("session-token"), Some("tok123"));
    let opaque = doc.first("opaque").unwrap();
    assert_eq!(opaque.attr("is-for"), Some("sg"));
    assert_eq!(opaque.value("tunnel-group"), Some("grp"));
    // `requestedAuthFieldsFromDictionary:` collects input names.
    assert_eq!(requested_fields(&doc), vec!["username", "password"]);
    assert!(!wants_group_select(&doc));
}

#[test]
fn xml_repeated_siblings_and_group_select() {
    let doc = cfg_auth(
        "<auth><form><select name=\"group_list\"><option>g1</option><option>g2</option></select>\
         <input name=\"username\"/></form></auth>",
    );
    assert!(wants_group_select(&doc));
    let form = doc.first("auth").unwrap().first("form").unwrap();
    let sel = form.first("select").unwrap();
    let opts: Vec<&str> = sel.all("option").map(|o| o.text.as_str()).collect();
    assert_eq!(opts, ["g1", "g2"]);
}

#[test]
fn init_xml_is_the_binarys_shape() {
    let xml = init_xml("uuid-9");
    assert!(xml.starts_with("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n<config-auth client=\"vpn\" type=\"init\" aggregate-auth-version=\"2\">"));
    assert!(xml.contains("<version who=\"vpn\">Shadowrocket OpenConnect</version>"));
    assert!(xml.contains("unique-id=\"uuid-9\""));
    assert!(xml.ends_with("</config-auth>"));
}

#[test]
fn reply_xml_emission_rules() {
    let srv = Server {
        user: "alice".into(),
        password: "secret".into(),
        path: "engineering".into(),
        uuid: "u-1".into(),
        ..Server::default()
    };
    let mut st = AuthState::new();
    st.tunnel_group = Some("tg".into());
    st.config_hash = Some("hh".into());
    // Fields requested: only username — password stays out.
    let xml = reply_xml(&st, &srv, &["username".to_string()], false);
    assert!(xml.contains("type=\"auth-reply\""));
    assert!(xml.contains("<opaque is-for=\"sg\">"));
    assert!(xml.contains("<tunnel-group>tg</tunnel-group>"));
    assert!(xml.contains("<config-hash>hh</config-hash>"));
    assert!(xml.contains("<username>alice</username>"));
    assert!(!xml.contains("<password>"));
    // Non-empty field set without group_list → no group-select.
    assert!(!xml.contains("<group-select>"));
    // Empty field set → both credentials + group-select from server.path.
    let xml = reply_xml(&st, &srv, &[], false);
    assert!(xml.contains("<username>alice</username>"));
    assert!(xml.contains("<password>secret</password>"));
    assert!(xml.contains("<group-select>engineering</group-select>"));
    // No path → "all".
    let srv2 = Server {
        user: "a".into(),
        ..Server::default()
    };
    let xml = reply_xml(&st, &srv2, &[], false);
    assert!(xml.contains("<group-select>all</group-select>"));
    assert!(!xml.contains("<password>")); // empty password never emitted
                                          // Explicit group_list select → emitted even with a nonempty field set.
    let xml = reply_xml(&st, &srv, &["username".to_string()], true);
    assert!(xml.contains("<group-select>engineering</group-select>"));
}

#[test]
fn reply_xml_escapes_and_opaque_gate() {
    let srv = Server {
        user: "a<&b".into(),
        ..Server::default()
    };
    let st = AuthState::new();
    // No opaque ever emitted without tunnel-group or group-alias.
    let xml = reply_xml(&st, &srv, &[], false);
    assert!(xml.contains("<username>a&lt;&amp;b</username>"));
    assert!(!xml.contains("<opaque"));
}

#[test]
fn cookie_filter_is_webvpn_only() {
    let mut st = AuthState::new();
    st.cookies.insert("webvpn".into(), "AAA".into());
    st.cookies.insert("webvpnLang".into(), "en".into());
    st.cookies.insert("unrelated".into(), "nope".into());
    let h = st.cookie_header(false);
    assert_eq!(h, "webvpn=AAA; webvpnLang=en");
    // with_token stamps webvpn from the session token only when absent.
    st.session_token = Some("TOK".into());
    assert_eq!(st.cookie_header(true), "webvpn=AAA; webvpnLang=en");
    st.cookies.clear();
    let h = st.cookie_header(true);
    assert_eq!(h, "webvpn=TOK");
}

#[test]
fn post_request_shape() {
    let st = AuthState::new();
    let req = String::from_utf8(post_request(&st, "vpn.test", "<x/>")).unwrap();
    assert!(req.starts_with(
        "POST / HTTP/1.1\r\nHost: vpn.test\r\nUser-Agent: AnyConnect Apple 4.10.06079\r\n"
    ));
    assert!(req.contains("X-CSTP-Version: 1\r\nX-Transcend-Version: 1\r\nX-Aggregate-Auth: 1\r\nX-AnyConnect-Platform: ios\r\nX-Cisco-No-Cache: 1\r\n"));
    assert!(req.contains("Content-Length: 4\r\nContent-Type: application/xml\r\n\r\n<x/>"));
    // Redirected auth path lands on the request line.
    let mut st2 = AuthState::new();
    st2.path = "/+CSCOE+/slogin.html".into();
    let req = String::from_utf8(post_request(&st2, "vpn.test", "<x/>")).unwrap();
    assert!(req.starts_with("POST /+CSCOE+/slogin.html HTTP/1.1"));
}

#[test]
fn connect_request_shape() {
    let mut st = AuthState::new();
    st.session_token = Some("deadbeef".into());
    let secret = [0xABu8; 48];
    let req = connect_request(&st, "vpn.test", &secret);
    assert!(req.starts_with("CONNECT /CSCOSSLC/tunnel HTTP/1.1\r\nHost: vpn.test\r\nUser-Agent: AnyConnect Apple 4.10.06079\r\nCookie: webvpn=deadbeef\r\n"));
    assert!(req.contains("X-CSTP-Hostname: vpn.test\r\nX-CSTP-Address-Type: IPv4\r\nX-CSTP-MTU: 1399\r\nX-CSTP-Base-MTU: 1399\r\n"));
    let expect_secret = "abab".repeat(24);
    assert!(req.contains(&format!("X-DTLS-Master-Secret: {expect_secret}\r\n")));
    assert!(req.contains("X-DTLS12-CipherSuite: ECDHE-ECDSA-AES256-GCM-SHA384:ECDHE-RSA-AES256-GCM-SHA384:ECDHE-ECDSA-AES128-GCM-SHA256:ECDHE-RSA-AES128-GCM-SHA256:AES128-GCM-SHA256\r\n\r\n"));
}

#[test]
fn http_response_reader() {
    let raw = b"HTTP/1.1 200 OK\r\nContent-Type: application/xml\r\nSet-Cookie: webvpn=abc\r\nSet-Cookie: webvpnLang=en\r\nContent-Length: 7\r\n\r\n<body/>xx";
    let mut cur: &[u8] = raw;
    let resp = read_http(&mut cur).unwrap();
    assert_eq!(resp.status, 200);
    assert_eq!(resp.header("content-type"), Some("application/xml"));
    let cookies: Vec<&str> = resp.header_all("set-cookie").collect();
    assert_eq!(cookies, ["webvpn=abc", "webvpnLang=en"]);
    // Content-Length 7 cuts the buffered body at exactly "<body/>".
    assert_eq!(resp.body, b"<body/>".to_vec());
}

#[test]
fn connect_response_returns_the_tail() {
    // After CONNECT's blank line the wire is CSTP — over-read bytes are
    // handed back for the frame buffer.
    let raw = b"HTTP/1.1 200 OK\r\nX-CSTP-Address: 10.1.1.5\r\nX-CSTP-DNS: 10.1.1.1\r\n\r\nSTF\x01\x00\x03\x00\x00xyz";
    let mut cur: &[u8] = raw;
    let (resp, tail) = read_connect_response(&mut cur).unwrap();
    assert_eq!(resp.status, 200);
    assert_eq!(resp.header("X-CSTP-Address"), Some("10.1.1.5"));
    assert_eq!(resp.header("X-CSTP-DNS"), Some("10.1.1.1"));
    assert_eq!(tail, b"STF\x01\x00\x03\x00\x00xyz".to_vec());
}

// ---------------------------------------------------------------------------
// Live interop — driven by scripts/interop.sh against real ocserv (the Cisco
// AnyConnect open-source server) running in WSL. Nothing shares our code.
// ---------------------------------------------------------------------------

mod interop {
    use super::super::{new, Server};
    use std::io::{self, Read, Write};
    use std::time::{Duration, Instant as StdInstant};

    fn srv() -> Server {
        let ep = std::env::var("SHADOWCORE_OC_ENDPOINT")
            .expect("set SHADOWCORE_OC_ENDPOINT=host:port (scripts/interop.sh does)");
        let (host, port) = ep.rsplit_once(':').expect("host:port");
        let mut s = Server::default();
        s.host = host.to_string();
        s.port = port.parse().expect("port");
        s.user = std::env::var("SHADOWCORE_OC_USER").unwrap_or_else(|_| "alice".into());
        s.password = std::env::var("SHADOWCORE_OC_PASSWORD").unwrap_or_else(|_| "secret".into());
        if let Ok(p) = std::env::var("SHADOWCORE_OC_CERT") {
            s.hpkp = crate::tls::pin_hex_of_file(&p).expect("pin");
        }
        s.sni = std::env::var("SHADOWCORE_OC_SNI").unwrap_or_default();
        s.uuid = std::env::var("SHADOWCORE_OC_UUID").unwrap_or_else(|_| "test-device".into());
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
                Err(e) => panic!("openconnect read: {e}"),
            }
        }
        got
    }

    /// Full auth → CONNECT → CSTP → smoltcp TCP through the tunnel.
    #[test]
    #[ignore = "needs ocserv in WSL: run scripts/interop.sh"]
    fn oc_interop_tcp() {
        let s = srv();
        let target =
            std::env::var("SHADOWCORE_OC_TARGET").expect("set SHADOWCORE_OC_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let mut conn = backend.dial(&target).expect("dial through tunnel");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: oc.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// UDP datagrams ride IP packets through the same CSTP channel.
    #[test]
    #[ignore = "needs ocserv in WSL: run scripts/interop.sh"]
    fn oc_interop_udp() {
        let s = srv();
        let target = std::env::var("SHADOWCORE_OC_UDP_TARGET")
            .expect("set SHADOWCORE_OC_UDP_TARGET=host:port");
        let (thost, tport) = target.split_once(':').expect("host:port");
        let backend = new(&s).expect("backend");
        assert!(backend.udp_capable());
        let mut chan = backend
            .dial_udp(thost, tport.parse().expect("port"), 1, false)
            .expect("dial_udp");
        const MSG: &[u8] = b"SHADOWCORE-OC-DGRAM";
        chan.send(MSG).expect("send");
        let deadline = StdInstant::now() + Duration::from_secs(20);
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
                Err(e) => panic!("openconnect udp recv: {e}"),
            }
        }
    }

    /// In-tunnel DNS: resolve a name via the server's X-CSTP-DNS nameserver.
    #[test]
    #[ignore = "needs ocserv in WSL: run scripts/interop.sh"]
    fn oc_interop_dns() {
        let s = srv();
        let backend = new(&s).expect("backend");
        // The ocserv config points DNS at the WSL host's resolver; dial a
        // name the test rig answers (dns.test → the echo's origin).
        let target =
            std::env::var("SHADOWCORE_OC_DNS_TARGET").expect("set SHADOWCORE_OC_DNS_TARGET");
        let mut conn = backend.dial(&target).expect("dial by name");
        conn.write_all(b"GET / HTTP/1.1\r\nHost: dns.test\r\nConnection: close\r\n\r\n")
            .expect("write");
        conn.flush().expect("flush");
        let got = read_to_marker(conn.as_mut(), b"SHADOWCORE-ORIGIN-OK");
        assert!(
            got.windows(20).any(|w| w == b"SHADOWCORE-ORIGIN-OK"),
            "missing marker in {got:?}"
        );
    }

    /// A wrong password must fail the auth exchange, not hang or connect.
    #[test]
    #[ignore = "needs ocserv in WSL: run scripts/interop.sh"]
    fn oc_interop_auth_failure() {
        let mut s = srv();
        s.password = "definitely-wrong".into();
        let backend = new(&s).expect("backend");
        let target =
            std::env::var("SHADOWCORE_OC_TARGET").expect("set SHADOWCORE_OC_TARGET=host:port");
        let err = backend.dial(&target).err().expect("bad password must fail");
        let msg = err.to_string();
        assert!(
            msg.contains("auth") || msg.contains("openconnect"),
            "unexpected error: {msg}"
        );
    }

    /// A CA pin that doesn't match the server cert must fail the TLS
    /// handshake before any auth bytes are sent.
    #[test]
    #[ignore = "needs ocserv in WSL: run scripts/interop.sh"]
    fn oc_interop_wrong_cert_pin() {
        let mut s = srv();
        // Pin to a cert that isn't the server's CA — a throwaway self-signed
        // DER blob works (any valid cert that isn't the CA).
        let other = std::env::var("SHADOWCORE_OC_WRONG_CERT")
            .expect("set SHADOWCORE_OC_WRONG_CERT=path to a different CA DER");
        s.hpkp = crate::tls::pin_hex_of_file(&other).expect("pin");
        let backend = new(&s).expect("backend");
        let target =
            std::env::var("SHADOWCORE_OC_TARGET").expect("set SHADOWCORE_OC_TARGET=host:port");
        let err = backend.dial(&target).err().expect("wrong CA pin must fail");
        let msg = err.to_string();
        assert!(
            msg.contains("certificate") || msg.contains("tls") || msg.contains("openconnect"),
            "unexpected error: {msg}"
        );
    }

    /// Throughput: 8 MiB ramp through CSTP.
    #[test]
    #[ignore = "needs ocserv in WSL: run scripts/interop.sh"]
    fn oc_interop_perf() {
        let s = srv();
        let target =
            std::env::var("SHADOWCORE_OC_TARGET").expect("set SHADOWCORE_OC_TARGET=host:port");
        let backend = new(&s).expect("backend");
        let t0 = StdInstant::now();
        let mut conn = backend.dial(&target).expect("dial");
        let dial_ms = t0.elapsed().as_secs_f64() * 1000.0;
        conn.write_all(
            b"GET /big?n=8388608 HTTP/1.1\r\nHost: oc.test\r\nConnection: close\r\n\r\n",
        )
        .expect("write");
        conn.flush().expect("flush");
        let deadline = StdInstant::now() + Duration::from_secs(120);
        let mut got = Vec::with_capacity(8 << 20);
        let mut ttfb = None;
        let mut buf = [0u8; 65536];
        while StdInstant::now() < deadline {
            match conn.read(&mut buf) {
                Ok(0) => break,
                Ok(n) => {
                    if ttfb.is_none() {
                        ttfb = Some(t0.elapsed());
                    }
                    got.extend_from_slice(&buf[..n]);
                }
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => {
                    std::thread::sleep(Duration::from_millis(2))
                }
                Err(e) => panic!("openconnect perf read: {e}"),
            }
        }
        let secs = t0.elapsed().as_secs_f64();
        let body_at = got
            .windows(4)
            .position(|w| w == b"\r\n\r\n")
            .map(|i| i + 4)
            .unwrap_or(0);
        let body = &got[body_at..];
        let ok = body.iter().enumerate().all(|(i, b)| *b == (i % 251) as u8);
        eprintln!(
            "oc perf: {} bytes in {:.2}s = {:.2} MB/s, dial={:.1}ms, ttfb={:?}, ramp_ok={}",
            body.len(),
            secs,
            body.len() as f64 / secs / 1e6,
            dial_ms,
            ttfb,
            ok
        );
        assert_eq!(body.len(), 8 << 20, "short body: {} bytes", body.len());
        assert!(ok, "ramp content mismatch");
    }
}
