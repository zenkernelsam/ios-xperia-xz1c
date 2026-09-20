use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use std::io;
use std::time::Duration;

pub struct Direct;

pub fn new(_s: &Server) -> Result<Box<dyn Backend>, String> {
    Ok(Box::new(Direct))
}

impl Backend for Direct {
    fn name(&self) -> &str {
        "direct"
    }
    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        // The device's own route, with the timeout the caller allowed: a destination that accepts and then
        // says nothing is a flow that ends rather than one that hangs.
        let stream = crate::backend::connect_within(target, timeout)?;
        stream.set_nodelay(true).ok();
        stream.set_read_timeout(Some(Duration::from_secs(300))).ok();
        Ok(Box::new(TcpStreamBox(stream)))
    }
}
