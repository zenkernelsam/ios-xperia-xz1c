//! Backend contract + registry (the shadow of `+[DLWBackend initialize]`'s
//! type->class dictionary). See PORT_SPEC §2.7.

pub mod direct;

use crate::io_util::Stream;
use std::collections::HashMap;
use std::io;

/// Outbound node description (subset of DLWServer).
#[derive(Clone, Debug)]
pub struct Server {
    pub kind: String,
    pub host: String,
    pub port: u16,
    pub password: String,
    pub method: String,
}

/// The DLWBackend contract collapsed to one call; handshake rides in Dial.
pub trait Backend: Send + Sync {
    fn name(&self) -> &str;
    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>>;
}

pub type Factory = fn(&Server) -> Result<Box<dyn Backend>, String>;

/// Built-in registry. New backends register here without touching core.
pub fn registry() -> HashMap<&'static str, Factory> {
    let mut m: HashMap<&'static str, Factory> = HashMap::new();
    m.insert("direct", direct::new);
    m.insert("DIRECT", direct::new);
    m
}

pub fn build(s: &Server) -> Result<Box<dyn Backend>, String> {
    let reg = registry();
    match reg.get(s.kind.as_str()) {
        Some(f) => f(s),
        None => Err(format!("backend type {:?} is not supported", s.kind)),
    }
}
