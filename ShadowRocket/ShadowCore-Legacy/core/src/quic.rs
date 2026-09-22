//! U3: DNS over QUIC (RFC 9250) - the transport whose standard *is* a QUIC stack.
//!
//! The engine reaches this through `ngtcp2`/`nghttp3` (the spec's QUIC family, §6.4); here it is
//! quinn, driven from this crate's own code. What the RFC fixes, and what is implemented:
//!
//! - The ALPN token is **`doq`** (§4.1.1), so the handshake agrees on the protocol before a byte of
//!   DNS goes anywhere.
//! - **One client-initiated bidirectional stream per query** (§4.2) - the first on stream 0 and then
//!   every fourth - which is also why DoQ needs no request id: the stream *is* the correlation.
//! - Every message is a **2-octet length field followed by the message** (§4.2), the same framing TCP
//!   has, so "the content of each QUIC stream is exactly the same as the content of a TCP connection
//!   that would manage exactly one query" (the RFC's own words).
//! - The client **MUST** send the FIN once the query is written, and the server after its last
//!   response (§4.2): a reply ends with the end of the stream, not with a byte count.
//! - The **Message ID MUST be 0** (§4.2.1) - stricter than DoH's "recommended", and a client that
//!   sent anything else would be relying on an id the stream already provides.
//!
//! Two things are deliberately not:
//!
//! - **No connection reuse.** Each query opens its own QUIC connection, where §5.5.1 expects a
//!   connection to be kept and streams added to it. That is correct and slower - a handshake per
//!   query - and it is exactly where a cache goes: the DoH path has one (`Kept`) and this does not.
//! - **No 0-RTT.** §4.5 makes session resumption and 0-RTT a client's option (`MAY`); this client
//!   takes the 1-RTT path, which is also quinn's default.
//!
//! The runtime is the price of the stack: quinn is async, so one `tokio` runtime comes with it. It is
//! entered once and each query is run to completion on the caller's thread, which is the same kind of
//! wait the DoT and DoH exchanges already make - they open a socket and block on it.

use std::net::SocketAddr;
use std::sync::atomic::{AtomicUsize, Ordering};
use std::sync::{Arc, Mutex};
use std::time::Duration;

/// The ALPN token a DoQ connection selects (§4.1.1).
pub const ALPN: &str = "doq";

/// The DoQ error codes (§4.3), so a connection that ended says what it meant.
pub fn error_name(code: u64) -> &'static str {
    match code {
        0x0 => "no error",
        0x1 => "the DoQ implementation encountered an internal error",
        0x2 => "the DoQ implementation encountered a protocol error",
        0x3 => "the client cancelled the request",
        0x4 => "the implementation was under excessive load",
        0x5 => "an unspecified error",
        0xd098ea5e => "reserved for alternative error codes",
        _ => "an unknown error code",
    }
}

/// One message on a stream: a 2-octet length followed by the message (§4.2).
pub fn frame(message: &[u8]) -> Result<Vec<u8>, String> {
    if message.len() > u16::MAX as usize {
        return Err(format!(
            "a {}-byte DNS message does not fit DoQ's 2-octet length field",
            message.len()
        ));
    }
    let mut out = Vec::with_capacity(2 + message.len());
    out.extend_from_slice(&(message.len() as u16).to_be_bytes());
    out.extend_from_slice(message);
    Ok(out)
}

/// Take one framed message off the front of `bytes`.
///
/// `Ok(None)` means the message is not all here yet - a reader waits for more rather than guessing at
/// a body it does not have - and `Ok(Some((message, used)))` says how much of `bytes` it took. The
/// `Err` case is a length the buffer cannot satisfy, which is the protocol error §4.2.1 names.
pub fn take_message(bytes: &[u8]) -> Result<Option<(Vec<u8>, usize)>, String> {
    if bytes.len() < 2 {
        return Ok(None);
    }
    let len = u16::from_be_bytes([bytes[0], bytes[1]]) as usize;
    if bytes.len() < 2 + len {
        return Ok(None);
    }
    Ok(Some((bytes[2..2 + len].to_vec(), 2 + len)))
}

/// The socket a DoQ client binds: QUIC runs over UDP, and which local address it takes does not
/// change the question.
pub const LOCAL: &str = "0.0.0.0:0";

/// A DoQ endpoint: the runtime the QUIC stack needs, and the endpoint itself.
///
/// `sni` and `ca` are the same pair every other TLS path in this kernel takes: the name the resolver's
/// certificate has to carry, and the anchor to pin instead of a public trust store.
pub struct Doq {
    /// The endpoint first, so it is dropped **before** the runtime: quinn's driver is a task on that
    /// runtime, and dropping the endpoint once the runtime is gone panics in a destructor (which
    /// aborts rather than failing a test). Struct fields drop in declaration order, so this order is
    /// the fix and not a style choice.
    endpoint: quinn::Endpoint,
    rt: tokio::runtime::Runtime,
    /// The connection this resolver is kept on, once one has been opened.
    ///
    /// RFC 9250 §5.5.1 expects a client to keep a connection and add a stream per query; a handshake
    /// per query is correct and slower, which is what this did before this field existed.
    kept: Mutex<Option<quinn::Connection>>,
    /// How many handshakes have been made, so "one connection, many queries" can be asserted rather
    /// than believed.
    handshakes: AtomicUsize,
}

impl Doq {
    /// Build the endpoint, with `doq` as the only protocol offered.
    pub fn new(ca: &str) -> Result<Doq, String> {
        // The crypt provider has to be named before any rustls config is built, and this crate has two
        // of them in the build (see `tls::ring_provider`).
        crate::tls::ring_provider();
        let roots = crate::tls::pinned_roots(ca).map_err(|e| e.to_string())?;
        let mut config = rustls::ClientConfig::builder()
            .with_root_certificates(roots)
            .with_no_client_auth();
        config.alpn_protocols = vec![ALPN.as_bytes().to_vec()];
        let crypto = quinn::crypto::rustls::QuicClientConfig::try_from(config)
            .map_err(|e| format!("the QUIC client config: {e}"))?;

        let rt = tokio::runtime::Builder::new_current_thread()
            .enable_all()
            .build()
            .map_err(|e| format!("the QUIC runtime: {e}"))?;
        // The endpoint has to be made while the runtime is current: quinn registers its socket with
        // the ambient reactor, and there is none outside one.
        let mut endpoint = {
            let _entered = rt.enter();
            quinn::Endpoint::client(LOCAL.parse().expect("a literal address"))
                .map_err(|e| format!("the QUIC socket: {e}"))?
        };
        // Without this the handshake would have no ALPN to offer and no anchor to check against -
        // which is the whole of what the config above is for.
        endpoint.set_default_client_config(quinn::ClientConfig::new(Arc::new(crypto)));
        Ok(Doq {
            endpoint,
            rt,
            kept: Mutex::new(None),
            handshakes: AtomicUsize::new(0),
        })
    }

    /// One query, on a stream of its own, run to completion.
    ///
    /// The connection is kept: RFC 9250 §5.5.1 expects a client to hold one and add a stream per
    /// query, and the engine's QUIC stack does exactly that. That is why this asks
    /// `kept_connection` rather than dialling - and why a query that fails on a kept connection
    /// forgets it, so the next one dials again instead of writing into a connection that is gone.
    pub fn ask(
        &self,
        at: SocketAddr,
        sni: &str,
        query: &[u8],
        timeout: Duration,
    ) -> Result<Vec<u8>, String> {
        let framed = frame(query)?;
        let conn = self.kept_connection(at, sni, timeout)?;
        let outcome = self.stream_query(&conn, &framed, at, timeout);
        if outcome.is_err() {
            // A failed stream is not always a dead connection, but the distinction costs a round trip
            // to make and keeping a connection that *is* dead is how a resolver stays broken.
            self.forget();
        }
        outcome
    }

    /// The transaction on a fresh stream: the query out with a FIN, the answer read to the FIN.
    fn stream_query(
        &self,
        conn: &quinn::Connection,
        framed: &[u8],
        at: SocketAddr,
        timeout: Duration,
    ) -> Result<Vec<u8>, String> {
        self.rt.block_on(async {
            let (mut send, mut recv) = conn.open_bi().await.map_err(|e| e.to_string())?;
            send.write_all(framed).await.map_err(|e| e.to_string())?;
            // §4.2: the FIN says no further data will be sent on this stream, which is the client's
            // half of the transaction.
            send.finish().map_err(|e| e.to_string())?;

            // The answer ends with the stream's end, so this reads until the FIN rather than until a
            // count: a reply split across stream frames costs nothing to reassemble.
            let mut wire = Vec::new();
            let read = tokio::time::timeout(timeout, async {
                loop {
                    let mut chunk = [0u8; 4096];
                    match recv.read(&mut chunk).await {
                        Ok(Some(n)) if n > 0 => wire.extend_from_slice(&chunk[..n]),
                        Ok(_) => break,
                        Err(e) => return Err(e.to_string()),
                    }
                }
                Ok(())
            })
            .await;
            // The stream is finished either way; the connection is the caller's and outlives this.
            match read {
                Err(_) => return Err(format!("{at} did not answer within {timeout:?}")),
                Ok(Err(e)) => return Err(format!("{at}: {e}")),
                Ok(Ok(())) => {}
            }

            let (message, used) = take_message(&wire)
                .map_err(|e| format!("{at}: {e}"))?
                .ok_or_else(|| format!("{at}: the stream ended inside a message"))?;
            if used != wire.len() {
                // §4.2.1's own protocol error: bytes past the message the length field named.
                return Err(format!(
                    "{at}: {} bytes after the message the length field named",
                    wire.len() - used
                ));
            }
            Ok(message)
        })
    }

    /// The connection to ask on: the kept one while it is alive, a fresh one otherwise.
    fn kept_connection(
        &self,
        at: SocketAddr,
        sni: &str,
        timeout: Duration,
    ) -> Result<quinn::Connection, String> {
        {
            let kept = self
                .kept
                .lock()
                .map_err(|_| "the connection lock".to_string())?;
            if let Some(conn) = kept.as_ref() {
                if conn.close_reason().is_none() {
                    return Ok(conn.clone());
                }
            }
        }
        let conn = self.rt.block_on(async {
            let connecting = self
                .endpoint
                .connect(at, sni)
                .map_err(|e| format!("{at}: {e}"))?;
            tokio::time::timeout(timeout, connecting)
                .await
                .map_err(|_| format!("the QUIC handshake with {at} took longer than {timeout:?}"))?
                .map_err(|e| format!("{at}: {e}"))
        })?;
        self.handshakes.fetch_add(1, Ordering::Relaxed);
        *self
            .kept
            .lock()
            .map_err(|_| "the connection lock".to_string())? = Some(conn.clone());
        Ok(conn)
    }

    /// Forget the kept connection, so the next query dials again.
    fn forget(&self) {
        if let Ok(mut kept) = self.kept.lock() {
            *kept = None;
        }
    }

    /// How many handshakes this resolver has made: one is the shape the RFC expects for many queries,
    /// and the count is how a test says so instead of trusting it.
    pub fn handshakes(&self) -> usize {
        self.handshakes.load(Ordering::Relaxed)
    }
}

impl Drop for Doq {
    /// Shut the connection and the endpoint down while the runtime is still here.
    ///
    /// The endpoint's driver is a task *on* that runtime, so a runtime dropped first waits for a task
    /// that is waiting on a timer nothing will cancel - measured at quinn's idle timeout, thirty
    /// seconds per endpoint, which is where it showed up (a test suite that passed slowly).
    fn drop(&mut self) {
        if let Ok(mut kept) = self.kept.lock() {
            if let Some(conn) = kept.take() {
                conn.close(0u32.into(), b"done");
                let _ = self.rt.block_on(async {
                    tokio::time::timeout(Duration::from_millis(200), conn.closed()).await
                });
            }
        }
        self.endpoint.close(0u32.into(), b"done");
        // Bounded, because a connection abandoned mid-handshake (a resolver that never answered)
        // keeps the endpoint from going idle until QUIC's own idle timeout - and a destructor that
        // waits thirty seconds for someone who is not coming is not a destructor, it is a hang.
        //
        // The timer is built **inside** the block, not as its argument: `tokio::time::timeout`
        // reaches for the runtime's timer when it is called, so evaluating it outside one panics
        // with the same "no reactor running" that `Incoming::accept` did - the same mistake twice,
        // which is why it is written down here rather than remembered.
        let _ = self.rt.block_on(async {
            tokio::time::timeout(Duration::from_millis(200), self.endpoint.wait_idle()).await
        });
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_message_is_a_two_octet_length_and_itself() {
        assert_eq!(frame(b"abc").unwrap(), b"\x00\x03abc".to_vec());
        // The same framing TCP has, which is the RFC's point: a stream carries what a one-query TCP
        // connection would.
        assert_eq!(&frame(b"abc").unwrap()[..2], &[0, 3]);
        assert_eq!(frame(b"").unwrap(), vec![0, 0]);
        assert!(frame(&vec![0u8; 65535]).is_ok(), "the field's maximum");
        let e = frame(&vec![0u8; 65536]).expect_err("refused");
        assert!(e.contains("2-octet"), "got: {e}");
    }

    #[test]
    fn a_message_is_taken_only_once_it_is_all_there() {
        // Nothing yet, and half a header.
        assert_eq!(take_message(b"").unwrap(), None);
        assert_eq!(take_message(b"\x00").unwrap(), None);
        // A header whose body has not arrived: the reader waits rather than guessing.
        assert_eq!(take_message(b"\x00\x05abc").unwrap(), None);
        let (message, used) = take_message(b"\x00\x05abcde").unwrap().expect("a message");
        assert_eq!(message, b"abcde");
        assert_eq!(used, 7);
        // Bytes past the message are the caller's to judge, and the client refuses them (§4.2.1).
        let (message, used) = take_message(b"\x00\x02ab\x00\x01c")
            .unwrap()
            .expect("a message");
        assert_eq!((message.as_slice(), used), (&b"ab"[..], 4));
    }

    #[test]
    fn the_error_codes_are_the_rfcs_own() {
        assert_eq!(error_name(0x0), "no error");
        assert!(error_name(0x2).contains("protocol error"));
        assert!(error_name(0x4).contains("load"));
        assert!(error_name(0xd098ea5e).contains("alternative"));
        assert!(error_name(0x99).contains("unknown"));
    }

    /// The ALPN token is what a resolver's handshake has to agree on, so it is pinned rather than
    /// left to whatever a config string happens to say.
    #[test]
    fn the_alpn_token_is_doq() {
        assert_eq!(ALPN, "doq");
    }

    /// A QUIC server for the test: quinn's own server side, told to answer **two** DoQ queries.
    ///
    /// The peer is a third-party implementation of the transport (quinn), and the DNS message inside
    /// is the same shape the Go node already validates in `interop.sh`, so a pass here says the
    /// framing, the ALPN and the stream lifecycle are what another implementation expects. Two
    /// streams rather than one, because the connection is kept (RFC 9250 §5.5.1) and that is the half
    /// a single query cannot show.
    fn serve_queries(
        cert: &Minted,
        answer: &[u8],
        queries: usize,
    ) -> (SocketAddr, std::thread::JoinHandle<usize>) {
        use std::sync::Mutex;
        let asked: Arc<Mutex<Vec<u8>>> = Arc::new(Mutex::new(Vec::new()));
        let seen = Arc::clone(&asked);
        let answer = answer.to_vec();

        let rt = tokio::runtime::Builder::new_current_thread()
            .enable_all()
            .build()
            .expect("a runtime");
        let addr: SocketAddr = "127.0.0.1:0".parse().expect("a literal");
        // Building the server inside the runtime, like the client's endpoint, for the same reason.
        let (endpoint, local) = {
            let _entered = rt.enter();
            let config = server_config(&cert.leaf, &cert.key);
            let endpoint = quinn::Endpoint::server(config, addr).expect("a QUIC server socket");
            let local = endpoint.local_addr().expect("its address");
            (endpoint, local)
        };

        let handle = std::thread::spawn(move || {
            let accepted = rt.block_on(endpoint.accept());
            let Some(incoming) = accepted else {
                return 0;
            };
            // `Incoming::accept` has to be called **inside** the runtime context: it is what builds
            // the connection, and quinn spawns that connection's driver with `tokio::spawn`, which
            // panics with "there is no reactor running" when it is evaluated as an argument to
            // `block_on` instead of within it.
            let conn = rt
                .block_on(async move {
                    let connecting = incoming
                        .accept()
                        .map_err(|e| format!("a connection attempt: {e}"))?;
                    connecting.await.map_err(|e| e.to_string())
                })
                .expect("the QUIC handshake completes against a pinned CA");
            // One stream per query, on the one connection: what a client that keeps its connection
            // looks like from the server side, and what the client's handshake count is checked
            // against.
            let mut messages: Vec<Vec<u8>> = Vec::new();
            for _ in 0..queries {
                let got = rt.block_on(async {
                    let (mut send, mut recv) = conn.accept_bi().await.expect("a stream per query");
                    let mut wire = Vec::new();
                    loop {
                        let mut chunk = [0u8; 4096];
                        match recv.read(&mut chunk).await {
                            Ok(Some(n)) if n > 0 => wire.extend_from_slice(&chunk[..n]),
                            Ok(_) => break,
                            Err(_) => break,
                        }
                    }
                    // The answer goes back on the same stream, framed the same way (§4.2), and the FIN
                    // says the response is complete.
                    send.write_all(&frame(&answer).expect("fits"))
                        .await
                        .expect("write");
                    send.finish().expect("finish");
                    wire
                });
                let (message, _) = take_message(&got).expect("framed").expect("a message");
                messages.push(message);
            }
            let count = messages.len();
            for message in messages {
                seen.lock().expect("the record").extend_from_slice(&message);
            }
            // The client keeps the connection, so the end of the answers is not the end of the
            // connection: this waits for the client to close it (which the test does by dropping its
            // `Doq`). Closing the endpoint here instead would cut the second answer in flight - the
            // failure was `connection lost` on exactly the second query.
            let _ = rt.block_on(conn.closed());
            // Shut the endpoint down while the runtime is still here, and drop it explicitly for the
            // same reason `Doq` declares its fields in the order it does. Both waits are bounded:
            // an endpoint that is waiting on a peer's timer must not hold the test thread for the
            // length of QUIC's idle timeout.
            endpoint.close(0u32.into(), b"shutdown");
            let _ = rt.block_on(async {
                tokio::time::timeout(Duration::from_millis(200), endpoint.wait_idle()).await
            });
            drop(endpoint);
            count
        });
        (local, handle)
    }

    /// A server config that presents `leaf` and speaks `doq`.
    ///
    /// The ALPN list is the point: without it the handshake ends with `peer doesn't support any
    /// known protocol`, which is what a DoQ client looks like to anything that is not a DoQ
    /// resolver.
    fn server_config(leaf: &str, key: &str) -> quinn::ServerConfig {
        crate::tls::ring_provider();
        let cert = std::fs::read(leaf).expect("the test's certificate");
        let key = std::fs::read(key).expect("the test's key");
        let key = rustls::pki_types::PrivateKeyDer::try_from(key).expect("a key");
        let mut tls = rustls::ServerConfig::builder()
            .with_no_client_auth()
            .with_single_cert(vec![cert.into()], key)
            .expect("a server config");
        tls.alpn_protocols = vec![ALPN.as_bytes().to_vec()];
        let crypto =
            quinn::crypto::rustls::QuicServerConfig::try_from(tls).expect("a QUIC server config");
        quinn::ServerConfig::with_crypto(Arc::new(crypto))
    }

    /// A CA and a leaf it signed, written beside each other, for `localhost`.
    ///
    /// Two certificates rather than one self-signed: rustls refuses a CA used as an end entity
    /// (`CaUsedAsEndEntity`), which is the same wall the Go interop node hit, so the client pins the
    /// **CA** and the server presents the **leaf**. A private key minted here keeps one out of the
    /// repository.
    fn mint_certificate(tag: &str) -> Minted {
        let dir = std::env::temp_dir();
        let stamp = format!("{}_{tag}", std::process::id());
        let mut ca_params = rcgen::CertificateParams::new(Vec::new()).expect("CA params");
        ca_params.is_ca = rcgen::IsCa::Ca(rcgen::BasicConstraints::Unconstrained);
        let ca_key = rcgen::KeyPair::generate().expect("a CA key");
        let ca = ca_params.self_signed(&ca_key).expect("a CA certificate");

        let leaf_params =
            rcgen::CertificateParams::new(vec!["localhost".to_string()]).expect("leaf params");
        let leaf_key = rcgen::KeyPair::generate().expect("a leaf key");
        let leaf = leaf_params
            .signed_by(&leaf_key, &ca, &ca_key)
            .expect("a leaf certificate");

        let ca_path = dir.join(format!("sc_doq_ca_{stamp}.der"));
        let leaf_path = dir.join(format!("sc_doq_leaf_{stamp}.der"));
        let key_path = dir.join(format!("sc_doq_leaf_{stamp}.key"));
        std::fs::write(&ca_path, ca.der()).expect("write the CA");
        std::fs::write(&leaf_path, leaf.der()).expect("write the leaf");
        std::fs::write(&key_path, leaf_key.serialize_der()).expect("write the key");
        Minted {
            ca: ca_path.to_string_lossy().to_string(),
            leaf: leaf_path.to_string_lossy().to_string(),
            key: key_path.to_string_lossy().to_string(),
        }
    }

    struct Minted {
        ca: String,
        leaf: String,
        key: String,
    }

    /// A DNS query with the id DoQ requires, which is the message the Go node's sections already know
    /// how to answer.
    fn a_query() -> Vec<u8> {
        let mut q = vec![0u8; 12];
        q[0] = 0; // id
        q[1] = 0;
        q[5] = 1; // one question
        q.extend_from_slice(b"\x07example\x03com\x00");
        q.extend_from_slice(&1u16.to_be_bytes()); // A
        q.extend_from_slice(&1u16.to_be_bytes()); // IN
        q
    }

    /// The whole transaction against a real QUIC peer: the handshake with ALPN `doq`, one stream, the
    /// framed query out with a FIN, the framed answer back, the stream ended.
    #[test]
    fn a_query_goes_out_on_its_own_stream_and_the_answer_comes_back() {
        let cert = mint_certificate("one");
        let mut answer = a_query();
        answer[2] = 0x81; // a response
        answer[3] = 0x80;
        answer.extend_from_slice(b"\x07example\x03com\x00");
        answer.extend_from_slice(&1u16.to_be_bytes());
        answer.extend_from_slice(&1u16.to_be_bytes());
        answer.extend_from_slice(&60u32.to_be_bytes()); // ttl
        answer.extend_from_slice(&4u16.to_be_bytes());
        answer.extend_from_slice(&[203, 0, 113, 9]);

        let (addr, server) = serve_queries(&cert, &answer, 2);
        let doq = Doq::new(&cert.ca).expect("an endpoint");
        let first = doq
            .ask(addr, "localhost", &a_query(), Duration::from_secs(5))
            .expect("an answer");
        let second = doq
            .ask(addr, "localhost", &a_query(), Duration::from_secs(5))
            .expect("a second answer");
        assert_eq!(first, answer, "the answer is the message the server framed");
        assert_eq!(second, answer, "and so is the second one");
        // §5.5.1's shape, stated as a count: two queries, one handshake. A resolver that dialled per
        // query would pass the two assertions above and fail this one.
        assert_eq!(
            doq.handshakes(),
            1,
            "two queries went out on one connection, not one connection each"
        );
        // The connection is the client's to end, and the server is waiting for exactly that.
        drop(doq);
        assert_eq!(
            server.join().expect("the server thread"),
            2,
            "and the node saw two streams on that connection"
        );
    }

    /// A resolver that is not there is reported as a handshake that did not complete, inside the
    /// allowance - the same window the other transports are held to.
    #[test]
    fn a_silent_resolver_is_given_up_on() {
        let cert = mint_certificate("silent");
        // Nothing is listening on this port: the QUIC handshake never starts.
        let dead: SocketAddr = "127.0.0.1:1".parse().expect("a literal");
        let doq = Doq::new(&cert.ca).expect("an endpoint");
        let started = std::time::Instant::now();
        let e = doq
            .ask(dead, "localhost", &a_query(), Duration::from_millis(300))
            .expect_err("refused");
        let elapsed = started.elapsed();
        assert!(
            elapsed < Duration::from_secs(3),
            "it took {elapsed:?}, which is not the allowance: {e}"
        );
    }

    /// The pinned CA is the same policy as the rest of the kernel: a certificate that is not the one
    /// pinned is refused, and the failure says so rather than falling back to a public trust store.
    #[test]
    fn a_certificate_that_is_not_pinned_is_refused() {
        let cert = mint_certificate("server");
        let other = mint_certificate("other");
        let mut answer = a_query();
        answer[2] = 0x81;
        let (addr, _server) = serve_queries(&cert, &answer, 1);
        let doq = Doq::new(&other.ca).expect("an endpoint");
        let e = doq
            .ask(addr, "localhost", &a_query(), Duration::from_secs(3))
            .expect_err("refused");
        assert!(
            e.contains("certificate") || e.contains("Certificate") || e.contains("invalid peer"),
            "got: {e}"
        );
    }
}
