//! The node that is a Lua script: the engine's Lua backend, driven by the five `wa_lua_*` hooks.
//!
//! `analysis/FORMATS_RECOVERED.md` §9 has the addresses and the contract; this module is the other half
//! of it - the part that *drives* a script over a connection. What settles the contract is not the
//! decompilation but the three scripts the appex ships (`trojan-backend.lua`, `http-backend.lua`,
//! `lightsword-backend.lua`), which the VM tests in `lua.rs` already load and drive hook by hook:
//!
//! - `wa_lua_on_flags_cb(ctx)` → an integer of `SUPPORT` bits. `TLS` means the script expects a TLS
//!   transport underneath it, so a node that asks for it and is not configured for TLS is refused rather
//!   than sent a plaintext head the script believes is private.
//! - `wa_lua_on_handshake_cb(ctx)` → true when the connection is ready. It is called in a loop: the
//!   script writes its head through `backend.write` (which lands in `ctx.written`), the answer is read
//!   back through the read hook, and the loop ends when the script says so.
//! - `wa_lua_on_read_cb(ctx, data)` and `wa_lua_on_write_cb(ctx, data)` → `(code, data)`. `DIRECT` means
//!   the bytes are the caller's, `HANDSHAKE` means they were consumed, `IGNORE` drops them, `CLOSE` ends
//!   the flow. **A hook the script does not define is the identity**, which is not a special case here
//!   but the reason `trojan-backend.lua` - which defines neither - still works.
//! - `wa_lua_on_close_cb(ctx)` on the way out, which is where the shipped scripts free their context.
//!
//! Two differences from the engine worth stating rather than discovering:
//!
//! - **One interpreter per flow.** The engine's backend object is per connection and its scripts key
//!   their state by uuid (all three do), but its VM's lifetime is not something the corpus settles. A
//!   fresh VM per dial is what makes `Backend: Send + Sync` true without a lock around every hook call,
//!   and it is what the http script needs: it writes its CONNECT whenever its `flags[uuid]` is unset,
//!   which a per-flow VM guarantees.
//! - **The engine's own writes go straight out.** `backend.write` is the script talking to the node,
//!   not the caller's data, so what it collected is flushed after every hook call while the caller's
//!   bytes go through `wa_lua_on_write_cb`.

use super::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::lua::{proxy, result, support, Context, Returned, Script};
use std::io::{self, Read, Write};
use std::sync::Arc;
use std::time::Duration;

/// How long a script's handshake may take, in rounds and in bytes.
///
/// A handshake is a handful of exchanges; a loop that needs more than this is a script looping, and a
/// flow that hangs in `dial` forever is worse than one that fails with a reason.
const HANDSHAKE_ROUNDS: usize = 64;
const HANDSHAKE_BYTES: usize = 64 * 1024;

/// `type=Lua`: the node's protocol is whatever `script=` implements.
pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.script.trim().is_empty() {
        return Err(format!(
            "the Lua node {} needs script=<file>; the script is what implements the protocol",
            srv.host
        ));
    }
    if srv.host.is_empty() || srv.port == 0 {
        return Err("a Lua node needs a host and a port".into());
    }
    // Loaded once here, so a script that does not compile or does not parse stops the start-up with the
    // file named, rather than the first flow. The VM that serves flows is per connection.
    Script::load(&srv.script, &srv.user, &srv.password, &srv.method)?;
    Ok(Box::new(Lua { srv: srv.clone() }))
}

struct Lua {
    srv: Server,
}

impl Backend for Lua {
    fn name(&self) -> &str {
        "Lua"
    }

    fn dial(&self, target: &str, timeout: Duration) -> io::Result<Box<dyn Stream>> {
        self.open(target, timeout).map_err(|e| {
            io::Error::new(
                io::ErrorKind::InvalidData,
                format!("the script {}: {e}", self.srv.script),
            )
        })
    }
}

impl Lua {
    fn open(&self, target: &str, timeout: Duration) -> Result<Box<dyn Stream>, String> {
        let (host, port) = target
            .rsplit_once(':')
            .ok_or_else(|| format!("{target:?} is not host:port"))?;
        let port: u16 = port
            .parse()
            .map_err(|_| format!("{target:?} does not end in a port"))?;

        let mut script = Script::load(
            &self.srv.script,
            &self.srv.user,
            &self.srv.password,
            &self.srv.method,
        )?;
        let mut context = Context::naming(host, port, &self.srv.password);
        context.proxy_type = proxy::NONE;
        context.address_bytes = address_bytes(host);
        context.method = self.srv.method.as_bytes().to_vec();
        context.password = self.srv.password.as_bytes().to_vec();

        // What the script says it is: the flags are how it asks for a transport, so a script that wants
        // TLS and a node that is not configured for it is a mismatch, not something to paper over.
        if script.has("wa_lua_on_flags_cb") {
            let flags = script.call("wa_lua_on_flags_cb", &mut context, b"")?.code;
            context.flags = flags;
            if flags & support::TLS != 0 && !self.srv.tls {
                return Err(
                    "the script asks for SUPPORT.TLS (it wrote a head meant for a TLS transport), and \
                     this node has no `tls`/`cert`; a script that expects TLS cannot be run over a \
                     plaintext socket"
                        .to_string(),
                );
            }
        }

        let mut stream = open_socket(&self.srv, timeout)?;

        // The handshake: the script writes its head, the node answers, until the script says done.
        let mut exchanged = 0usize;
        let pre_read = loop {
            push(&mut stream, &mut context.written)?;
            if !script.has("wa_lua_on_handshake_cb") {
                break Vec::new();
            }
            let done = script
                .call("wa_lua_on_handshake_cb", &mut context, b"")?
                .code
                != 0;
            push(&mut stream, &mut context.written)?;
            if done {
                break Vec::new();
            }
            exchanged += 1;
            if exchanged > HANDSHAKE_ROUNDS {
                return Err(format!(
                    "its handshake is still going after {HANDSHAKE_ROUNDS} exchanges; a script that \
                     loops here would hang the caller instead of failing it"
                ));
            }
            let mut answer = [0u8; 4096];
            let n = stream
                .read(&mut answer)
                .map_err(|e| format!("reading the node's answer: {e}"))?;
            if n == 0 {
                return Err(
                    "the node closed while the script's handshake was still running".into(),
                );
            }
            if script.has("wa_lua_on_read_cb") {
                let reply = script.call("wa_lua_on_read_cb", &mut context, &answer[..n])?;
                push(&mut stream, &mut context.written)?;
                match reply.code {
                    // Consumed by the handshake.
                    code if code == result::HANDSHAKE => {}
                    // Data the caller asked for, arriving before the handshake formally ended.
                    code if code == result::DIRECT => break data_of(&reply, &answer[..n]),
                    code if code == result::IGNORE => {}
                    code if code == result::CLOSE => {
                        return Err("the script closed the flow during its handshake".into())
                    }
                    other => {
                        return Err(format!(
                            "wa_lua_on_read_cb answered {other} during the handshake, which is not one \
                             of the codes this layer knows"
                        ))
                    }
                }
            }
        };

        Ok(Box::new(LuaStream {
            stream,
            script,
            context,
            pre_read,
            pre_at: 0,
            plain: Vec::new(),
            plain_at: 0,
            pending: Vec::new(),
            pending_at: 0,
        }))
    }
}

/// The destination in the encoding the scripts' `get_address_bytes` expects: the raw address for an
/// IPv4/IPv6 literal, and empty for a name, which the scripts read through `get_address_host` instead.
fn address_bytes(host: &str) -> Vec<u8> {
    if let Ok(ip) = host.parse::<std::net::Ipv4Addr>() {
        return ip.octets().to_vec();
    }
    if let Ok(ip) = host.parse::<std::net::Ipv6Addr>() {
        return ip.octets().to_vec();
    }
    Vec::new()
}

/// The channel a script is reached over, TLS included, because `SUPPORT.TLS` is a script saying what it
/// expects to be running on.
fn open_socket(srv: &Server, timeout: Duration) -> Result<Box<dyn Stream>, String> {
    let tcp = super::connect_to_node(srv.front.as_ref(), &srv.host, srv.port, timeout)
        .map_err(|e| format!("connecting to {}:{}: {e}", srv.host, srv.port))?;
    tcp.set_nodelay(true).ok();
    tcp.set_read_timeout(Some(timeout)).ok();
    tcp.set_write_timeout(Some(timeout)).ok();
    if !srv.tls {
        return Ok(Box::new(TcpStreamBox(tcp)));
    }
    let sni = if srv.sni.is_empty() {
        srv.host.clone()
    } else {
        srv.sni.clone()
    };
    let roots =
        Arc::new(crate::tls::pinned_roots(&srv.cert).map_err(|e| format!("pinned roots: {e}"))?);
    let stream = crate::tls::connect(tcp, &sni, roots).map_err(|e| format!("tls: {e}"))?;
    Ok(Box::new(stream))
}

/// The bytes a hook's second return means: `Same` is the buffer it was handed, `Changed` is its own.
fn data_of(reply: &crate::lua::Reply, given: &[u8]) -> Vec<u8> {
    match &reply.data {
        Returned::Same => given.to_vec(),
        Returned::Changed(bytes) => bytes.clone(),
    }
}

/// Push what a hook wrote through `backend.write`, which is the script talking to the node.
fn push(stream: &mut Box<dyn Stream>, written: &mut Vec<u8>) -> Result<(), String> {
    if written.is_empty() {
        return Ok(());
    }
    stream
        .write_all(written)
        .map_err(|e| format!("writing what the script produced: {e}"))?;
    stream.flush().ok();
    written.clear();
    Ok(())
}

/// A flow through a script.
///
/// Its hooks are called on the caller's own reads and writes rather than from a thread of its own: a
/// script is single-threaded state, and `shareable_across_threads` says so, which leaves `poll_pipe` as
/// the driver and keeps the hook calls on one thread.
struct LuaStream {
    stream: Box<dyn Stream>,
    script: Script,
    context: Context,
    /// Bytes the handshake already received that belong to the caller.
    pre_read: Vec<u8>,
    pre_at: usize,
    /// What the read hook produced and the caller has not taken yet.
    plain: Vec<u8>,
    plain_at: usize,
    /// What the write hook produced and the socket has not taken.
    pending: Vec<u8>,
    pending_at: usize,
}

impl LuaStream {
    /// Run one hook over `data`, returning the code and the bytes it means.
    fn hook(&mut self, method: &str, data: &[u8]) -> io::Result<(i64, Vec<u8>)> {
        if !self.script.has(method) {
            // A script that does not define a hook passes the bytes through, which is what
            // `trojan-backend.lua` relies on for both directions.
            return Ok((result::DIRECT, data.to_vec()));
        }
        let reply = self
            .script
            .call(method, &mut self.context, data)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
        push(&mut self.stream, &mut self.context.written)
            .map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))?;
        Ok((reply.code, data_of(&reply, data)))
    }

    fn flush(&mut self) -> io::Result<()> {
        while self.pending_at < self.pending.len() {
            match self.stream.write(&self.pending[self.pending_at..]) {
                Ok(0) => break,
                Ok(n) => self.pending_at += n,
                Err(ref e) if e.kind() == io::ErrorKind::WouldBlock => break,
                Err(ref e) if e.kind() == io::ErrorKind::Interrupted => continue,
                Err(e) => return Err(e),
            }
        }
        if self.pending_at >= self.pending.len() {
            self.pending.clear();
            self.pending_at = 0;
        }
        Ok(())
    }
}

impl Read for LuaStream {
    fn read(&mut self, out: &mut [u8]) -> io::Result<usize> {
        if out.is_empty() {
            return Ok(0);
        }
        // Whatever is already in hand goes out first: the handshake's leftover, then what a hook
        // produced that was longer than this read asked for.
        if self.pre_at < self.pre_read.len() || self.plain_at < self.plain.len() {
            let (buffer, at) = if self.pre_at < self.pre_read.len() {
                (&self.pre_read, &mut self.pre_at)
            } else {
                (&self.plain, &mut self.plain_at)
            };
            let take = (buffer.len() - *at).min(out.len());
            out[..take].copy_from_slice(&buffer[*at..*at + take]);
            *at += take;
            if self.pre_at >= self.pre_read.len() {
                self.pre_read.clear();
                self.pre_at = 0;
            }
            if self.plain_at >= self.plain.len() {
                self.plain.clear();
                self.plain_at = 0;
            }
            return Ok(take);
        }

        let mut raw = [0u8; 8192];
        let n = self.stream.read(&mut raw)?;
        if n == 0 {
            return Ok(0);
        }
        let (code, data) = self.hook("wa_lua_on_read_cb", &raw[..n])?;
        match code {
            code if code == result::DIRECT => {
                self.plain = data;
                self.plain_at = 0;
            }
            code if code == result::IGNORE => return Ok(0),
            code if code == result::CLOSE => return Ok(0),
            other => {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    format!(
                        "wa_lua_on_read_cb answered {other}, which is not a code this layer knows"
                    ),
                ))
            }
        }
        self.read(out)
    }
}

impl Write for LuaStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        if buf.is_empty() {
            return Ok(0);
        }
        self.flush()?;
        if self.pending_at < self.pending.len() {
            // Nothing more is taken while an earlier hook's output is still queued: the caller keeps its
            // bytes and comes back when the descriptor is writable.
            return Ok(0);
        }
        let (code, data) = self.hook("wa_lua_on_write_cb", buf)?;
        match code {
            code if code == result::DIRECT => {}
            code if code == result::IGNORE => return Ok(buf.len()),
            code if code == result::CLOSE => {
                self.stream
                    .shutdown_write()
                    .map_err(|e| io::Error::other(e.to_string()))?;
                return Ok(buf.len());
            }
            other => {
                return Err(io::Error::new(
                    io::ErrorKind::InvalidData,
                    format!(
                        "wa_lua_on_write_cb answered {other}, which is not a code this layer knows"
                    ),
                ))
            }
        }
        self.pending = data;
        self.pending_at = 0;
        self.flush()?;
        Ok(buf.len())
    }

    fn flush(&mut self) -> io::Result<()> {
        LuaStream::flush(self)
    }
}

impl Stream for LuaStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "a script's flow is one interpreter with one context, and cannot be split",
        ))
    }

    fn shutdown_write(&self) -> io::Result<()> {
        self.stream.shutdown_write()
    }

    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.stream.set_nonblocking(on)
    }

    fn shareable_across_threads(&self) -> bool {
        // One interpreter, one context, and a hook call mutates both: `poll_pipe` is the driver.
        false
    }

    #[cfg(unix)]
    fn socket(&self) -> Option<crate::poller::Socket> {
        self.stream.socket()
    }

    fn wants_write(&self) -> bool {
        self.pending_at < self.pending.len()
    }
}

impl Drop for LuaStream {
    fn drop(&mut self) {
        // `wa_lua_on_close_cb` is the fifth hook, and the shipped scripts free their context here. Its
        // answer is a code with nothing to do with it: the flow is already over.
        if !self.script.has("wa_lua_on_close_cb") {
            return;
        }
        if let Ok(reply) = self
            .script
            .call("wa_lua_on_close_cb", &mut self.context, b"")
        {
            if reply.code != result::SUCCESS {
                crate::log::warn(format!(
                    "[lua] wa_lua_on_close_cb answered {} rather than SUCCESS",
                    reply.code
                ));
            }
        }
        // Nothing is written after a close: the socket may already be gone.
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::net::TcpListener;

    /// The appex that ships the author's own scripts; a vendor artifact rather than part of this tree, so
    /// a test that wants it says so and returns.
    const APPEX: &str = concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../unpacked/Payload/Shadowrocket.app/PlugIns/PacketTunnel.appex"
    );

    fn script_path(name: &str) -> Option<String> {
        let path = format!("{APPEX}/{name}");
        std::path::Path::new(&path).exists().then_some(path)
    }

    fn node(script: String, port: u16) -> Server {
        Server {
            kind: "Lua".into(),
            host: "127.0.0.1".into(),
            port,
            script,
            ..Server::default()
        }
    }

    /// A server that only echoes, for a script with no handshake hook: there is no head to answer, so a
    /// CONNECT-shaped far side would make the test about the harness rather than about the script.
    fn echo_server() -> (u16, std::thread::JoinHandle<Vec<u8>>) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let port = listener.local_addr().expect("addr").port();
        let handle = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            let mut seen = Vec::new();
            let mut buf = [0u8; 1024];
            loop {
                match sock.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        seen.extend_from_slice(&buf[..n]);
                        sock.write_all(&buf[..n]).expect("echo");
                    }
                    Err(_) => break,
                }
            }
            seen
        });
        (port, handle)
    }

    /// What a CONNECT-shaped far side returns: the head it read first, and the bytes it was sent after.
    type ProxyThread = std::thread::JoinHandle<(Vec<u8>, Vec<u8>)>;

    /// An HTTP proxy that answers the CONNECT and then echoes: enough to be the node on the far side of
    /// a flow, without borrowing anything from this kernel.
    fn connect_proxy() -> (u16, ProxyThread) {
        let listener = TcpListener::bind("127.0.0.1:0").expect("bind");
        let port = listener.local_addr().expect("addr").port();
        let handle = std::thread::spawn(move || {
            let (mut sock, _) = listener.accept().expect("accept");
            // The head, read to the end of its headers.
            let mut seen = Vec::new();
            let mut byte = [0u8; 1];
            while !seen.ends_with(b"\r\n\r\n") {
                match sock.read(&mut byte) {
                    Ok(0) => break,
                    Ok(_) => seen.push(byte[0]),
                    Err(e) => panic!("the proxy could not read the head: {e}"),
                }
            }
            sock.write_all(b"HTTP/1.1 200 Connection established\r\n\r\n")
                .expect("the answer");
            sock.flush().expect("flush");
            // Then echo, so a byte that arrives is a byte that comes back.
            let mut data = Vec::new();
            let mut buf = [0u8; 1024];
            loop {
                match sock.read(&mut buf) {
                    Ok(0) => break,
                    Ok(n) => {
                        data.extend_from_slice(&buf[..n]);
                        sock.write_all(&buf[..n]).expect("echo");
                        sock.flush().expect("flush");
                    }
                    Err(_) => break,
                }
            }
            (seen, data)
        });
        (port, handle)
    }

    /// The engine's own `http-backend.lua` as a node: it writes the CONNECT, eats the answer's header, and
    /// then passes bytes both ways. This is the layer working end to end through a script nobody here
    /// wrote.
    #[test]
    fn the_author_s_http_script_carries_a_flow() {
        let Some(script) = script_path("http-backend.lua") else {
            return;
        };
        let (port, proxy) = connect_proxy();
        let backend = new(&node(script, port)).expect("the Lua backend");
        let mut flow = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial through the script");

        flow.write_all(b"a request to the far side").expect("write");
        flow.flush().expect("flush");
        let mut echoed = [0u8; 25];
        let mut filled = 0;
        while filled < echoed.len() {
            match flow.read(&mut echoed[filled..]) {
                Ok(0) => break,
                Ok(n) => filled += n,
                Err(e) => panic!("reading through the script: {e}"),
            }
        }
        assert_eq!(&echoed[..filled], b"a request to the far side");
        drop(flow);

        let (head, data) = proxy.join().expect("the proxy thread");
        assert_eq!(
            head,
            b"CONNECT example.com:443 HTTP/1.1\r\nHost: example.com:443\r\nProxy-Connection: \
              Keep-Alive\r\n\r\n",
            "the head the script wrote reached the node"
        );
        assert_eq!(data, b"a request to the far side");
    }

    /// A script that defines only the write hook: the missing ones are the identity, and the one that is
    /// there is really called - which is what makes `trojan-backend.lua` (no read or write hook at all)
    /// work rather than a special case.
    #[test]
    fn a_hook_the_script_does_not_define_passes_bytes_through() {
        let path =
            std::env::temp_dir().join(format!("shadowcore-lua-node-{}.lua", std::process::id()));
        std::fs::write(
            &path,
            "function wa_lua_on_write_cb(ctx, data)\n\
               return backend.RESULT.DIRECT, string.upper(data)\n\
             end\n",
        )
        .expect("write the script");
        let (port, echo) = echo_server();
        let backend = new(&node(path.to_string_lossy().into_owned(), port)).expect("backend");
        let mut flow = backend
            .dial("example.com:443", Duration::from_secs(5))
            .expect("dial");
        // There is no handshake hook, so nothing goes out on the way in - and no read hook either, so the
        // echo comes back through untouched. The write hook is what this test is about.
        flow.write_all(b"lower case").expect("write");
        flow.flush().expect("flush");
        let mut back = [0u8; 10];
        let mut filled = 0;
        while filled < back.len() {
            match flow.read(&mut back[filled..]) {
                Ok(0) => break,
                Ok(n) => filled += n,
                Err(e) => panic!("reading back: {e}"),
            }
        }
        assert_eq!(
            &back[..filled],
            b"LOWER CASE",
            "the read hook is absent, so this is the echo"
        );
        drop(flow);
        let data = echo.join().expect("the echo thread");
        assert_eq!(data, b"LOWER CASE", "the write hook ran");

        let _ = std::fs::remove_file(&path);
    }

    /// Without a script there is nothing to run, and the refusal names what is missing.
    #[test]
    fn a_lua_node_without_a_script_is_refused() {
        let srv = Server {
            kind: "Lua".into(),
            host: "127.0.0.1".into(),
            port: 443,
            ..Server::default()
        };
        let e = new(&srv).err().expect("a refusal");
        assert!(e.contains("script="), "got: {e}");
    }

    /// A script that does not parse stops the start-up, with the file named, rather than the first flow.
    #[test]
    fn a_broken_script_is_refused_at_build_time() {
        let path =
            std::env::temp_dir().join(format!("shadowcore-lua-bad-{}.lua", std::process::id()));
        std::fs::write(&path, "function half(ctx, data)\n  return 1,\n").expect("write");
        let srv = node(path.to_string_lossy().into_owned(), 443);
        let e = new(&srv).err().expect("a refusal");
        assert!(e.contains("half") || e.contains("syntax"), "got: {e}");
        let _ = std::fs::remove_file(&path);
    }

    /// The flags hook's TLS bit is a script saying what it expects underneath it, and a node that cannot
    /// provide it is refused rather than handed a plaintext socket.
    #[test]
    fn a_script_that_asks_for_tls_is_refused_without_it() {
        let path =
            std::env::temp_dir().join(format!("shadowcore-lua-tls-{}.lua", std::process::id()));
        std::fs::write(
            &path,
            "function wa_lua_on_flags_cb(ctx)\n  return backend.SUPPORT.TLS\nend\n",
        )
        .expect("write");
        let srv = node(path.to_string_lossy().into_owned(), 443);
        let backend = new(&srv).expect("backend");
        let e = backend
            .dial("example.com:443", Duration::from_secs(5))
            .err()
            .expect("a refusal");
        assert!(e.to_string().contains("TLS"), "got: {e}");
        let _ = std::fs::remove_file(&path);
    }
}
