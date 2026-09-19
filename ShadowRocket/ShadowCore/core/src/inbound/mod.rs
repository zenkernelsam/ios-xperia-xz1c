//! Inbound listeners: SOCKS5 / HTTP CONNECT (mixed = sniff first byte).
//! Each connection resolves a target then hands off to a Backend.

pub mod http;
pub mod socks5;

use crate::backend::Backend;
use crate::io_util::{pipe, Duplex, Prefixed, TcpStreamBox};
use std::io::Read;
use std::net::{TcpListener, TcpStream};
use std::sync::Arc;
use std::thread;

#[derive(Clone, Copy)]
pub enum Mode {
    Socks5,
    Http,
    Mixed,
}

type Handshake = fn(&mut dyn Duplex) -> Result<String, String>;

fn pick(mode: Mode, first: u8) -> Handshake {
    match mode {
        Mode::Socks5 => socks5::handshake,
        Mode::Http => http::handshake,
        Mode::Mixed => {
            if first == 0x05 {
                socks5::handshake
            } else {
                http::handshake
            }
        }
    }
}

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

fn handle(mut c: TcpStream, backend: Arc<dyn Backend>, mode: Mode) -> std::io::Result<()> {
    c.set_nodelay(true).ok();
    let target = match mode {
        Mode::Mixed => {
            let mut b = [0u8; 1];
            if c.read(&mut b)? == 0 {
                return Ok(());
            }
            let mut p = Prefixed::new(b[0], c);
            let t = pick(Mode::Mixed, b[0])(&mut p);
            c = p.into_inner();
            t
        }
        _ => {
            let mut d: &mut dyn Duplex = &mut c;
            pick(mode, 0)(&mut d)
        }
    };
    let target = match target {
        Ok(t) => t,
        Err(_) => return Ok(()),
    };
    match backend.dial(&target) {
        Ok(remote) => pipe(Box::new(TcpStreamBox(c)), remote),
        Err(e) => eprintln!("[shadowcore] dial {target} via {} failed: {e}", backend.name()),
    }
    Ok(())
}
