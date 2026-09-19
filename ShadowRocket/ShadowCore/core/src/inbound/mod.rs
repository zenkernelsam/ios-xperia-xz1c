//! Inbound listeners: SOCKS5 / HTTP CONNECT (mixed = sniff first byte).
//! Each connection resolves a target then hands off to a Backend.

pub mod http;
pub mod socks5;

use crate::backend::Backend;
use crate::io_util::{pipe, Conn};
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
            if !remote.shareable_across_threads() {
                // Better a precise refusal than a hang: this relay is one thread
                // per direction, which a session that owns both cannot take.
                eprintln!(
                    "[shadowcore] {} needs the poll-driven relay (run as a TUN proxy); \
                     refusing {target}",
                    backend.name()
                );
                return Ok(());
            }
            pipe(conn.into_stream(), remote)
        }
        Err(e) => eprintln!("[shadowcore] dial {target} via {} failed: {e}", backend.name()),
    }
    Ok(())
}
