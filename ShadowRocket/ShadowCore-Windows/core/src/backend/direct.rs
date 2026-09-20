use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use std::io;
use std::net::TcpStream;
use std::time::Duration;

pub struct Direct;

pub fn new(_s: &Server) -> Result<Box<dyn Backend>, String> {
    Ok(Box::new(Direct))
}

impl Backend for Direct {
    fn name(&self) -> &str {
        "direct"
    }
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let stream = TcpStream::connect(target)?;
        stream.set_nodelay(true).ok();
        stream.set_read_timeout(Some(Duration::from_secs(300))).ok();
        Ok(Box::new(TcpStreamBox(stream)))
    }
}
