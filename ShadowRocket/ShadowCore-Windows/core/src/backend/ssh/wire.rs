//! SSH wire primitives — the byte-level codec PacketTunnel's vendored
//! `ssh_session` stack produces and consumes (RFC 4253 §5 types).
//!
//! `W` builds payloads; `R` parses them. Every accessor bounds-checks and
//! returns `None` on truncation — the C original returns -1/-5 on the same
//! paths (see `ssh_session_process` payload readers).

use num_bigint::BigUint;
use std::io;

pub(crate) struct W(pub Vec<u8>);

impl W {
    pub fn new() -> Self {
        W(Vec::with_capacity(256))
    }
    pub fn u8(&mut self, v: u8) -> &mut Self {
        self.0.push(v);
        self
    }
    pub fn u32(&mut self, v: u32) -> &mut Self {
        self.0.extend_from_slice(&v.to_be_bytes());
        self
    }
    pub fn u64(&mut self, v: u64) -> &mut Self {
        self.0.extend_from_slice(&v.to_be_bytes());
        self
    }
    pub fn raw(&mut self, b: &[u8]) -> &mut Self {
        self.0.extend_from_slice(b);
        self
    }
    /// `string` = u32 length + bytes.
    pub fn str(&mut self, b: &[u8]) -> &mut Self {
        self.u32(b.len() as u32).raw(b)
    }
    pub fn name_list(&mut self, names: &[&str]) -> &mut Self {
        self.str(names.join(",").as_bytes())
    }
    /// `mpint` — RFC 4251 §5: two's-complement, so a set high bit prepends 0.
    /// Mirrors the normalization loop in the KEX handlers (`__str[0] < 0` →
    /// insert 0 byte; leading zeroes trimmed).
    pub fn mpint(&mut self, v: &BigUint) -> &mut Self {
        self.str(&mpint_bytes(v))
    }
}

/// Big-endian magnitude with the mpint sign guard applied; zero → empty.
pub(crate) fn mpint_bytes(v: &BigUint) -> Vec<u8> {
    use num_traits::Zero;
    if v.is_zero() {
        return Vec::new();
    }
    let mut b = v.to_bytes_be();
    if b.first().map_or(false, |t| t & 0x80 != 0) {
        b.insert(0, 0);
    }
    b
}

pub(crate) struct R<'a> {
    pub buf: &'a [u8],
    pub off: usize,
}

impl<'a> R<'a> {
    pub fn new(buf: &'a [u8]) -> Self {
        R { buf, off: 0 }
    }
    pub fn left(&self) -> usize {
        self.buf.len() - self.off
    }
    pub fn u8(&mut self) -> Option<u8> {
        let b = *self.buf.get(self.off)?;
        self.off += 1;
        Some(b)
    }
    pub fn u32(&mut self) -> Option<u32> {
        let b = self.buf.get(self.off..self.off + 4)?;
        self.off += 4;
        Some(u32::from_be_bytes(b.try_into().unwrap()))
    }
    pub fn take(&mut self, n: usize) -> Option<&'a [u8]> {
        let b = self.buf.get(self.off..self.off + n)?;
        self.off += n;
        Some(b)
    }
    pub fn str(&mut self) -> Option<&'a [u8]> {
        let n = self.u32()? as usize;
        self.take(n)
    }
    /// mpint → BigUint; empty is 0, high-bit bytes are magnitude (the
    /// sign-guard byte is skipped since SSH values here are positive).
    pub fn mpint(&mut self) -> Option<BigUint> {
        let b = self.str()?;
        Some(BigUint::from_bytes_be(b))
    }
    pub fn str_utf8(&mut self) -> Option<String> {
        String::from_utf8(self.str()?.to_vec()).ok()
    }
}

pub(crate) fn bad(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::InvalidData, format!("ssh: {msg}"))
}

pub(crate) fn dead(msg: &str) -> io::Error {
    io::Error::new(io::ErrorKind::ConnectionAborted, format!("ssh: {msg}"))
}
