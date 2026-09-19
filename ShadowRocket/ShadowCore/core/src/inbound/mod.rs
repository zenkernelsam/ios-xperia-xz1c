//! Inbound listeners: SOCKS5 / HTTP CONNECT (mixed = sniff first byte).
//! Each connection resolves a target then hands off to a Backend.

pub mod http;
pub mod socks5;

use crate::backend::Backend;
use crate::io_util::{pipe, poll_pipe, Conn, Stream};
use std::net::{TcpListener, TcpStream};
use std::sync::Arc;
use std::thread;

#[derive(Clone, Copy)]
pub enum Mode {
    Socks5,
    Http,
    Mixed,
}

type Handshake = fn(&mut Conn) -> Result<String, String>;

pub fn serve(listener: TcpListener, backend: Arc<dyn Backend>, mode: Mode) {
    for conn in listener.incoming() {
        let c = match conn {
            Ok(c) => c,
            Err(_) => continue,
        };
        let backend = Arc::clone(&backend);
        thread::spawn(move || {
            let _ = handle(c, backend, mode);
        });
    }
}

fn handle(c: TcpStream, backend: Arc<dyn Backend>, mode: Mode) -> std::io::Result<()> {
    c.set_nodelay(true).ok();
    let (mut conn, hs) = match mode {
        // Sniff the first byte: 0x05 is SOCKS5, anything else goes to HTTP.
        Mode::Mixed => {
            let mut conn = Conn::new(c, None);
            match conn.peek_byte()? {
                Some(0x05) => (conn, socks5::handshake as Handshake),
                Some(_) => (conn, http::handshake as Handshake),
                None => return Ok(()),
            }
        }
        Mode::Socks5 => (Conn::new(c, None), socks5::handshake as Handshake),
        Mode::Http => (Conn::new(c, None), http::handshake as Handshake),
    };
    let target = match hs(&mut conn) {
        Ok(t) => t,
        Err(_) => return Ok(()),
    };
    match backend.dial(&target) {
        Ok(remote) => {
            let client = conn.into_stream();
            if let Err(e) = relay(client, remote) {
                eprintln!("[shadowcore] {} cannot relay {target}: {e}", backend.name());
            }
        }
        Err(e) => eprintln!(
            "[shadowcore] dial {target} via {} failed: {e}",
            backend.name()
        ),
    }
    Ok(())
}

/// Move bytes both ways with the cheapest shape the pair allows.
///
/// One thread running a poll loop is the default: it costs one thread per
/// connection where the two-thread copy costs three (the connection's own
/// thread plus one per direction), and it is the only shape that can drive a
/// stream owning both directions, which is what a TLS session is. The
/// two-thread copy stays as the fallback for a stream with no descriptor to
/// wait on, which the in-memory devices in tests are.
fn relay(client: Box<dyn Stream>, remote: Box<dyn Stream>) -> Result<(), String> {
    #[cfg(unix)]
    if client.raw_fd().is_some() && remote.raw_fd().is_some() {
        return poll_pipe(client, remote).map_err(|e| e.to_string());
    }
    if !remote.shareable_across_threads() {
        // Better a precise refusal than a hang: this stream owns both
        // directions and offers no descriptor, so neither shape can carry it.
        return Err("it owns both directions and has no descriptor to poll".into());
    }
    pipe(client, remote);
    Ok(())
}
