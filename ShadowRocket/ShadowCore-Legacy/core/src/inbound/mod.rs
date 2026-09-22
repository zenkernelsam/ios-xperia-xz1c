//! Inbound listeners: SOCKS5 / HTTP CONNECT (mixed = sniff first byte).
//! Each connection resolves a target then hands off to a Backend.

pub mod http;
pub mod socks5;

use crate::backend::Backend;
use crate::io_util::{pipe, poll_pipe, Conn, Stream};
#[cfg(unix)]
use crate::relay_pool;
use std::net::{TcpListener, TcpStream};
use std::sync::Arc;
use std::thread;
use std::time::Duration;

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
    // The listening proxy has no timeout of its own to hand over, so it uses the same default a tunnel uses.
    match backend.dial(&target, Duration::from_secs(10)) {
        Ok(remote) => {
            let client = conn.into_stream();
            if let Err(e) = relay(client, remote) {
                crate::log::warn(format!(
                    "[shadowcore] {} cannot relay {target}: {e}",
                    backend.name()
                ));
            }
        }
        Err(e) => crate::log::warn(format!(
            "[shadowcore] dial {target} via {} failed: {e}",
            backend.name()
        )),
    }
    Ok(())
}

/// Move bytes both ways with the cheapest shape the pair allows.
///
/// One thread running `poll_pipe` is the default, and that is a measured choice
/// rather than an inherited one. A worker pool driving many relays in one poll
/// set (`relay_pool`) is the shape that stops the thread count from growing with
/// the connection count, but head to head it is 19% slower with one connection
/// and 29% slower with sixteen: a worker pays a fixed cost per pass - draining
/// its wakeup socket, taking the submission queue, and polling even when the
/// relay it is about to advance was already known to be ready - and one loop per
/// connection avoids all three by advancing its single relay and skipping the
/// poll while bytes are moving. The numbers and the relay A/B that produced
/// them live in `relay_pool`; until that cost is paid off the pool is reachable
/// by setting `SHADOWCORE_RELAY_POOL`, so the comparison can be repeated
/// against the shipping binary instead of by editing this file.
///
/// `pipe` stays as the fallback for a stream with no descriptor to wait on,
/// which the in-memory devices in tests are.
fn relay(client: Box<dyn Stream>, remote: Box<dyn Stream>) -> Result<(), String> {
    #[cfg(unix)]
    if client.socket().is_some() && remote.socket().is_some() {
        if relay_pool::enabled() {
            if let Some(pool) = relay_pool::RelayPool::global() {
                return pool.submit(client, remote).map_err(|e| e.to_string());
            }
        }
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
