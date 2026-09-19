//! Inbound listeners: SOCKS5 / HTTP CONNECT (mixed = sniff first byte).
//! Each connection resolves a target then hands off to a Backend.

pub mod http;
pub mod socks5;

use crate::backend::Backend;
use crate::io_util::{pipe, poll_pipe, Conn};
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
            if remote.shareable_across_threads() {
                // The fast shape: one blocking thread per direction.
                pipe(client, remote)
            } else if let Err(e) = poll_pipe(client, remote) {
                // A session that owns both directions needs the interleaving
                // loop, and that loop needs a descriptor to wait on. Without one
                // a precise refusal beats a hang.
                eprintln!(
                    "[shadowcore] {} cannot be relayed to {target}: {e}",
                    backend.name()
                );
            }
        }
        Err(e) => eprintln!("[shadowcore] dial {target} via {} failed: {e}", backend.name()),
    }
    Ok(())
}
