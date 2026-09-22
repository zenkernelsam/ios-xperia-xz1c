//! `DLWLuaBackend` — the protocol engine lives in a Lua script.
//!
//! PacketTunnel embeds a real Lua 5.3 VM (`luaL_newstate`/`luaL_openlibs` in
//! `sub_1000AF358`), registers four vendored modules (`http`, `crypto`,
//! `network`, `backend` via `luaL_requiref(..., glb=1)` so they land in both
//! `package.loaded` and `_G`), creates a global `settings` table
//! `{user,password,method}`, then `luaL_loadfilex` + `lua_pcallk` the script
//! resolved by `DLWServer.luaFile`. One VM per server settings object, shared
//! by every connection, serialized by an unfair lock.
//!
//! The backend object is a lightuserdata the script receives as the first
//! argument of every callback:
//!
//!   wa_lua_on_handshake_cb(ctx)               -> bool   (missing/err -> true)
//!   wa_lua_on_flags_cb(ctx)                   -> int    SUPPORT bitmask
//!   wa_lua_on_write_cb(ctx, data)             -> code, data
//!   wa_lua_on_read_cb(ctx, data)              -> code, data
//!
//! `backendExecuteMethod:context:data:code:`: code = first return via
//! `lua_tointegerx(-2)`, data = second via `lua_tolstring(-1)`; an empty/nil
//! data return yields nil (NOT the input); missing callback or pcall error
//! returns the input untouched; identical bytes return the input object.
//!
//! Flags (`DLWBackend.flags`): bit0 set on every read (feeds `backendHasFailed`
//! which is `(flags & 1) == 0`), bit1 = write-passthrough latch (RESULT.DIRECT),
//! bit2 = read-passthrough latch, bit4 (0x10) = "script asked for TLS" set when
//! `on_flags() & SUPPORT.TLS`.
//!
//! `backendWriteData:` short-circuits to the input when flags&2 or
//! `on_flags() & SUPPORT.DIRECT_WRITE`; code 4 latches flag 2.
//! `backendReadData:state:` flags|=1 always; flags&4 or
//! `on_flags() & SUPPORT.DIRECT_READ` short-circuit to input with state 0.
//! Read code map: -1 -> state 2 (error/close), 0 -> state 0, 1 -> state 1,
//! 2 -> state untouched (caller init 0), 3 -> state 4 (re-run handshake, data
//! discarded), 4 -> state 0 + flags|=4. The relay layer delivers the returned
//! data for every state except 4 (handshake) and 8 (UDP switch, unreachable
//! from Lua).

use std::collections::HashMap;
use std::io::{self, Read, Write};
use std::net::{Ipv4Addr, Ipv6Addr, TcpStream};
use std::path::PathBuf;
use std::sync::atomic::{AtomicI64, Ordering};
use std::sync::{Arc, Mutex, MutexGuard, OnceLock};

use mlua::{AnyUserData, Function, LightUserData, Lua, MetaMethod, MultiValue, Table, Value};

use crate::backend::{Backend, Server};
use crate::io_util::{Stream, TcpStreamBox};
use crate::tls;

// ---------------------------------------------------------------------------
// Per-connection context — the `DLWLuaBackend` object the script sees as its
// lightuserdata. Every field the C API reads sits here; Cells are safe because
// all access happens under the VM mutex (the engine's os_unfair_lock).
// ---------------------------------------------------------------------------

struct LuaCtx {
    /// `DLWBackend.flags` — bit0 read-seen, bit1 write-direct, bit2 read-direct,
    /// bit4 TLS-requested. Atomic so the stream stays Send+Sync; all mutation
    /// happens under the VM lock anyway.
    flags: AtomicI64,
    /// `DLWBackend.counter` — script-managed scratch counter.
    counter: AtomicI64,
    /// `DLWLuaBackend.uid` — NSUUID generated in backendConnectWithHost.
    uid: String,
    /// `DLWBackend.host`/`port`/`isConnect` — the client target, not the proxy.
    host: String,
    port: u16,
    #[allow(dead_code)]
    is_connect: bool,
    /// `server.method` / `server.password` for the getters.
    method: String,
    password: String,
    /// `writeProxyWithBytes:length:` — bytes the script injects upstream via
    /// `backend.write`. Drained onto the socket after each callback returns,
    /// preserving the engine's emit-now ordering relative to the callback's
    /// transformed result.
    inject: Mutex<Vec<u8>>,
    /// The `data` ivar `backend.free` releases. No C API writes it; we keep a
    /// clearable slot so `free` is still meaningful to scripts.
    scratch: Mutex<Option<Vec<u8>>>,
}

fn ctx_ptr(ctx: &Arc<LuaCtx>) -> *mut std::ffi::c_void {
    Arc::as_ptr(ctx) as *const LuaCtx as *mut std::ffi::c_void
}

fn arg_ctx(args: &MultiValue, idx: usize) -> Option<&'static LuaCtx> {
    match args.get(idx) {
        Some(Value::LightUserData(u)) if !u.0.is_null() => {
            Some(unsafe { &*(u.0 as *const LuaCtx) })
        }
        _ => None,
    }
}

fn arg_bytes(v: Option<&Value>) -> Option<Vec<u8>> {
    // lua_tolstring semantics: strings pass through, numbers coerce, anything
    // else is NULL.
    match v {
        Some(Value::String(s)) => Some(s.as_bytes().to_vec()),
        Some(Value::Integer(i)) => Some(i.to_string().into_bytes()),
        Some(Value::Number(n)) => Some(n.to_string().into_bytes()),
        _ => None,
    }
}

fn lua_truthy(v: Option<&Value>) -> bool {
    // lua_toboolean: only nil and false are falsy.
    !matches!(v, None | Some(Value::Nil) | Some(Value::Boolean(false)))
}

fn arg_int(v: Option<&Value>) -> i64 {
    // lua_tointegerx: numbers truncate toward zero, anything else -> 0.
    match v {
        Some(Value::Integer(i)) => *i,
        Some(Value::Number(n)) => *n as i64,
        _ => 0,
    }
}

fn bad_arg(name: &str, msg: &str) -> mlua::Error {
    mlua::Error::BadArgument {
        to: Some(name.into()),
        pos: 1,
        name: None,
        cause: Arc::new(mlua::Error::RuntimeError(msg.into())),
    }
}

// ---------------------------------------------------------------------------
// Shared lua_State cache — PacketTunnel keeps one VM per server settings
// object for the process lifetime. Key = script path + credentials.
// ---------------------------------------------------------------------------

static VMS: OnceLock<Mutex<HashMap<String, Arc<Mutex<Lua>>>>> = OnceLock::new();

fn vm_cache() -> &'static Mutex<HashMap<String, Arc<Mutex<Lua>>>> {
    VMS.get_or_init(|| Mutex::new(HashMap::new()))
}

/// `-[DLWServer luaFile]`: `path` -> strip extension -> bundle lookup for
/// `<stem>.lua`; else `<bundle>/lua/<path>`. Our bundle is the working
/// directory: try `<stem>.lua`, then `lua/<path>`, then `path` verbatim.
fn resolve_lua_file(path: &str) -> Option<PathBuf> {
    let p = PathBuf::from(path);
    let stem = p.with_extension("");
    let cand1 = stem.with_extension("lua");
    if cand1.is_file() {
        return Some(cand1);
    }
    let cand2 = PathBuf::from("lua").join(path);
    if cand2.is_file() {
        return Some(cand2);
    }
    if p.is_file() {
        return Some(p);
    }
    None
}

fn make_vm(srv: &Server, script: Option<PathBuf>) -> Result<Arc<Mutex<Lua>>, String> {
    let lua = Lua::new();
    register_modules(&lua).map_err(|e| format!("lua: module init: {e}"))?;

    // `settings` global, built before the script runs (engine order).
    let settings = lua
        .create_table()
        .map_err(|e| format!("lua: settings: {e}"))?;
    settings
        .set("user", srv.user.as_str())
        .and_then(|_| settings.set("password", srv.password.as_str()))
        .and_then(|_| settings.set("method", srv.method.as_str()))
        .map_err(|e| format!("lua: settings: {e}"))?;
    lua.globals()
        .set("settings", settings)
        .map_err(|e| format!("lua: settings: {e}"))?;

    // `luaL_loadfilex` + `pcall`: errors are logged and ignored — the VM (and
    // any globals the script managed to define) survives.
    if let Some(path) = script {
        match std::fs::read(&path) {
            Ok(bytes) => {
                let name = path.to_string_lossy().into_owned();
                if let Err(e) = lua.load(&bytes[..]).set_name(&name).exec() {
                    eprintln!("backend lua <{}> error code: {}", srv.uuid, e);
                }
            }
            Err(e) => eprintln!("backend lua <{}> error code: {}", srv.uuid, e),
        }
    }
    Ok(Arc::new(Mutex::new(lua)))
}

fn vm_for(srv: &Server) -> Result<Arc<Mutex<Lua>>, String> {
    let script = resolve_lua_file(&srv.path);
    let key = format!(
        "{}\u{0}{}\u{0}{}\u{0}{}",
        script
            .as_ref()
            .map(|p| p.to_string_lossy().into_owned())
            .unwrap_or_else(|| format!("missing:{}", srv.path)),
        srv.user,
        srv.password,
        srv.method
    );
    let mut cache = vm_cache().lock().map_err(|_| "lua: vm cache poisoned")?;
    if let Some(vm) = cache.get(&key) {
        return Ok(vm.clone());
    }
    let vm = make_vm(srv, script)?;
    cache.insert(key, vm.clone());
    Ok(vm)
}

// ---------------------------------------------------------------------------
// Module registration — `luaL_requiref(name, openf, glb=1)`:
// package.loaded[name] = mod and _G[name] = mod.
// ---------------------------------------------------------------------------

fn register_modules(lua: &Lua) -> mlua::Result<()> {
    let loaded: Table = lua.globals().get::<Table>("package")?.get("loaded")?;
    for (name, t) in [
        ("http", http_module(lua)?),
        ("network", network_module(lua)?),
        ("backend", backend_module(lua)?),
        ("crypto", crypto_module(lua)?),
    ] {
        loaded.set(name, t.clone())?;
        lua.globals().set(name, t)?;
    }
    Ok(())
}

// ---------------------------------------------------------------------------
// `http` module — sub_10005BD00/sub_10005BBC0:
// METHOD<ws>*HTTP/1.[01]\r\n, where the URI is skipped by scanning for the
// first whitespace after the method token.
// ---------------------------------------------------------------------------

const HTTP_METHODS: [&[u8]; 7] = [
    b"GET ",
    b"POST ",
    b"HEAD ",
    b"OPTIONS ",
    b"TRACE ",
    b"PUT ",
    b"DELETE ",
];

fn is_space(b: u8) -> bool {
    matches!(b, b' ' | 0x09..=0x0D)
}

fn is_http_request(s: &[u8]) -> i64 {
    for m in HTTP_METHODS {
        if s.starts_with(m) {
            let mut i = m.len();
            // scan to first whitespace (the URI region)
            while i < s.len() && !is_space(s[i]) {
                i += 1;
            }
            // skip the whitespace run
            while i < s.len() && is_space(s[i]) {
                i += 1;
            }
            return (s[i..].starts_with(b"HTTP/1.0\r\n") || s[i..].starts_with(b"HTTP/1.1\r\n"))
                as i64;
        }
    }
    0
}

fn http_module(lua: &Lua) -> mlua::Result<Table> {
    let t = lua.create_table()?;
    t.set(
        "is_http_request",
        lua.create_function(|_, s: mlua::LuaString| Ok(is_http_request(&s.as_bytes())))?,
    )?;
    Ok(t)
}

// ---------------------------------------------------------------------------
// `network` module — byte order helpers (sub_10014D430..).
// htons/htonl return byte strings; ntohs/ntohl take strings, return integers.
// ---------------------------------------------------------------------------

fn network_module(lua: &Lua) -> mlua::Result<Table> {
    let t = lua.create_table()?;
    t.set(
        "htons",
        lua.create_function(|lua, n: i64| lua.create_string((n as u16).to_be_bytes()))?,
    )?;
    t.set(
        "htonl",
        lua.create_function(|lua, n: i64| lua.create_string((n as u32).to_be_bytes()))?,
    )?;
    t.set(
        "ntohs",
        lua.create_function(|_, s: mlua::LuaString| {
            let b = s.as_bytes();
            if b.len() < 2 {
                return Err(bad_arg("ntohs", "need 2 bytes"));
            }
            Ok(u16::from_be_bytes([b[0], b[1]]) as i64)
        })?,
    )?;
    t.set(
        "ntohl",
        lua.create_function(|_, s: mlua::LuaString| {
            let b = s.as_bytes();
            if b.len() < 4 {
                return Err(bad_arg("ntohl", "need 4 bytes"));
            }
            Ok(u32::from_be_bytes([b[0], b[1], b[2], b[3]]) as i64)
        })?,
    )?;
    Ok(t)
}

// ---------------------------------------------------------------------------
// `backend` module — sub_100151084 table + sub_100150848.. sub_100150FFC.
// Every function's first argument is the backend lightuserdata (arg_ctx).
// ---------------------------------------------------------------------------

fn enum_table(lua: &Lua, entries: &[(&str, i64)]) -> mlua::Result<Table> {
    let t = lua.create_table()?;
    for (k, v) in entries {
        t.set(*k, *v)?;
    }
    Ok(t)
}

fn backend_module(lua: &Lua) -> mlua::Result<Table> {
    let t = lua.create_table()?;

    // set_flags/get_flags share one impl: argc==2 sets, then returns flags.
    let flags_impl = lua.create_function(|_, args: MultiValue| {
        let c = arg_ctx(&args, 0).ok_or_else(|| bad_arg("backend.flags", "ctx"))?;
        if args.len() == 2 {
            c.flags.store(arg_int(args.get(1)), Ordering::Relaxed);
        }
        Ok(c.flags.load(Ordering::Relaxed))
    })?;
    t.set("set_flags", flags_impl.clone())?;
    t.set("get_flags", flags_impl)?;

    let counter_impl = lua.create_function(|_, args: MultiValue| {
        let c = arg_ctx(&args, 0).ok_or_else(|| bad_arg("backend.counter", "ctx"))?;
        if args.len() == 2 {
            c.counter.store(arg_int(args.get(1)), Ordering::Relaxed);
        }
        Ok(c.counter.load(Ordering::Relaxed))
    })?;
    t.set("set_counter", counter_impl.clone())?;
    t.set("get_counter", counter_impl)?;

    t.set(
        "get_uuid",
        lua.create_function(|_, args: MultiValue| Ok(arg_ctx(&args, 0).map(|c| c.uid.clone())))?,
    )?;
    t.set(
        "get_proxy_type",
        lua.create_function(|_, _args: MultiValue| Ok(3_i64))?,
    )?;
    t.set(
        "get_address_type",
        lua.create_function(|_, args: MultiValue| {
            let c = arg_ctx(&args, 0).ok_or_else(|| bad_arg("get_address_type", "ctx"))?;
            Ok(addr_type(&c.host) as i64)
        })?,
    )?;
    t.set(
        "get_address_host",
        lua.create_function(|_, args: MultiValue| Ok(arg_ctx(&args, 0).map(|c| c.host.clone())))?,
    )?;
    t.set(
        "get_address_bytes",
        lua.create_function(|_, args: MultiValue| {
            let c = arg_ctx(&args, 0).ok_or_else(|| bad_arg("get_address_bytes", "ctx"))?;
            Ok(addr_bytes(&c.host))
        })?,
    )?;
    t.set(
        "get_address_port",
        lua.create_function(|_, args: MultiValue| Ok(arg_ctx(&args, 0).map(|c| c.port as i64)))?,
    )?;
    t.set(
        "get_method_bytes",
        lua.create_function(|_, args: MultiValue| Ok(arg_ctx(&args, 0).map(|c| c.method.clone())))?,
    )?;
    t.set(
        "get_password_bytes",
        lua.create_function(|_, args: MultiValue| {
            Ok(arg_ctx(&args, 0).map(|c| c.password.clone()))
        })?,
    )?;

    // backend.write(ctx, data[, done_cb]) -> writeProxyWithBytes:length:
    // then invoke the optional completion callback with the ctx.
    t.set(
        "write",
        lua.create_function(|_, args: MultiValue| {
            let c = arg_ctx(&args, 0).ok_or_else(|| bad_arg("backend.write", "ctx"))?;
            if let Some(d) = arg_bytes(args.get(1)) {
                c.inject.lock().expect("lua inject").extend_from_slice(&d);
            }
            if args.len() == 3 {
                if let Some(Value::Function(f)) = args.get(2) {
                    let _ = f.call::<()>(LightUserData(ctx_ptr_from(c)));
                }
            }
            Ok(())
        })?,
    )?;
    t.set(
        "free",
        lua.create_function(|_, args: MultiValue| {
            if let Some(c) = arg_ctx(&args, 0) {
                *c.scratch.lock().expect("lua scratch") = None;
            }
            Ok(())
        })?,
    )?;
    t.set(
        "debug",
        lua.create_function(|_, args: MultiValue| {
            if let Some(b) = arg_bytes(args.get(0)) {
                eprintln!("lua backend => {}", String::from_utf8_lossy(&b));
            }
            Ok(())
        })?,
    )?;

    t.set(
        "ADDRESS",
        enum_table(
            lua,
            &[("IPV4", 1), ("INVALID", 2), ("DOMAIN", 3), ("IPV6", 4)],
        )?,
    )?;
    t.set(
        "PROXY",
        enum_table(
            lua,
            &[
                ("NONE", 0),
                ("HTTP_PLAIN", 1),
                ("HTTP_TUNNEL", 2),
                ("SOCKS_TUNNEL", 3),
                ("REWRITE_LOCAL", 4),
                ("REWRITE_302", 5),
                ("REWRITE_REJECT", 6),
                ("REWRITE_PROXY", 7),
            ],
        )?,
    )?;
    t.set(
        "SUPPORT",
        enum_table(
            lua,
            &[
                ("NONE", 0),
                ("TLS", 1),
                ("DIRECT_WRITE", 2),
                ("DIRECT_READ", 4),
            ],
        )?,
    )?;
    t.set(
        "RESULT",
        enum_table(
            lua,
            &[
                ("ERROR", -1),
                ("SUCCESS", 0),
                ("IGNORE", 1),
                ("CLOSE", 2),
                ("HANDSHAKE", 3),
                ("DIRECT", 4),
            ],
        )?,
    )?;
    Ok(t)
}

fn ctx_ptr_from(c: &LuaCtx) -> *mut std::ffi::c_void {
    c as *const LuaCtx as *mut std::ffi::c_void
}

/// `inet_pton(AF_INET)` then `inet_pton(AF_INET6)`, else domain.
fn addr_type(host: &str) -> u8 {
    if host.parse::<Ipv4Addr>().is_ok() {
        1
    } else if host.parse::<Ipv6Addr>().is_ok() {
        4
    } else {
        3
    }
}

fn addr_bytes(host: &str) -> Vec<u8> {
    if let Ok(v4) = host.parse::<Ipv4Addr>() {
        v4.octets().to_vec()
    } else if let Ok(v6) = host.parse::<Ipv6Addr>() {
        v6.octets().to_vec()
    } else {
        host.as_bytes().to_vec()
    }
}

// ---------------------------------------------------------------------------
// `crypto` module — lua-openssl-style surface (sub_1000D2300 registrar).
// Implemented: list, hex, digest(+object), encrypt/decrypt(+objects),
// hmac(+object), rand. The asymmetric/cert surface (sign, verify, pkey,
// x509, x509_ca) is registered but raises — scripts that need it fail
// loudly inside their pcall, exactly like an engine error.
// ---------------------------------------------------------------------------

fn hex_lower(b: &[u8]) -> String {
    const H: &[u8; 16] = b"0123456789abcdef";
    let mut s = String::with_capacity(b.len() * 2);
    for &x in b {
        s.push(H[(x >> 4) as usize] as char);
        s.push(H[(x & 15) as usize] as char);
    }
    s
}

// ---- digests ---------------------------------------------------------------

#[derive(Clone)]
enum Md {
    Md5(md5::Md5),
    Sha1(sha1::Sha1),
    Sha224(sha2::Sha224),
    Sha256(sha2::Sha256),
    Sha384(sha2::Sha384),
    Sha512(sha2::Sha512),
    Ripemd(ripemd::Ripemd160),
    B2b(blake2::Blake2b512),
    B2s(blake2::Blake2s256),
}

impl Md {
    fn update(&mut self, data: &[u8]) {
        match self {
            Md::Md5(d) => md5::Digest::update(d, data),
            Md::Sha1(d) => sha1::Digest::update(d, data),
            Md::Sha224(d) => sha2::Digest::update(d, data),
            Md::Sha256(d) => sha2::Digest::update(d, data),
            Md::Sha384(d) => sha2::Digest::update(d, data),
            Md::Sha512(d) => sha2::Digest::update(d, data),
            Md::Ripemd(d) => ripemd::Digest::update(d, data),
            Md::B2b(d) => blake2::Digest::update(d, data),
            Md::B2s(d) => blake2::Digest::update(d, data),
        }
    }
    fn finish(&mut self) -> Vec<u8> {
        match self {
            Md::Md5(d) => md5::Digest::finalize_reset(d).to_vec(),
            Md::Sha1(d) => sha1::Digest::finalize_reset(d).to_vec(),
            Md::Sha224(d) => sha2::Digest::finalize_reset(d).to_vec(),
            Md::Sha256(d) => sha2::Digest::finalize_reset(d).to_vec(),
            Md::Sha384(d) => sha2::Digest::finalize_reset(d).to_vec(),
            Md::Sha512(d) => sha2::Digest::finalize_reset(d).to_vec(),
            Md::Ripemd(d) => ripemd::Digest::finalize_reset(d).to_vec(),
            Md::B2b(d) => blake2::Digest::finalize_reset(d).to_vec(),
            Md::B2s(d) => blake2::Digest::finalize_reset(d).to_vec(),
        }
    }
    fn reset(&mut self) {
        *self = md_by_name(self.name()).expect("live md has a name");
    }
    fn name(&self) -> &'static str {
        match self {
            Md::Md5(_) => "md5",
            Md::Sha1(_) => "sha1",
            Md::Sha224(_) => "sha224",
            Md::Sha256(_) => "sha256",
            Md::Sha384(_) => "sha384",
            Md::Sha512(_) => "sha512",
            Md::Ripemd(_) => "ripemd160",
            Md::B2b(_) => "blake2b512",
            Md::B2s(_) => "blake2s256",
        }
    }
    fn block_size(&self) -> usize {
        match self {
            Md::Md5(_) | Md::Sha1(_) | Md::Sha224(_) | Md::Sha256(_) | Md::Ripemd(_) => 64,
            Md::Sha384(_) | Md::Sha512(_) => 128,
            Md::B2b(_) => 128,
            Md::B2s(_) => 64,
        }
    }
}

/// `EVP_get_digestbyname` — the names OpenSSL knows that this build can serve.
fn md_by_name(name: &str) -> Option<Md> {
    let n: String = name
        .to_ascii_lowercase()
        .chars()
        .filter(|c| *c != '-')
        .collect();
    Some(match n.as_str() {
        "md5" => Md::Md5(md5::Md5::new()),
        "sha1" | "ssl3sha1" => Md::Sha1(sha1::Sha1::new()),
        "sha224" => Md::Sha224(sha2::Sha224::new()),
        "sha256" | "ssl3sha256" => Md::Sha256(sha2::Sha256::new()),
        "sha384" => Md::Sha384(sha2::Sha384::new()),
        "sha512" | "ssl3sha512" => Md::Sha512(sha2::Sha512::new()),
        "ripemd160" | "ripemd" | "rmd160" => Md::Ripemd(ripemd::Ripemd160::new()),
        "blake2b512" => Md::B2b(blake2::Blake2b512::new()),
        "blake2s256" => Md::B2s(blake2::Blake2s256::new()),
        _ => return None,
    })
}

const DIGEST_NAMES: &[&str] = &[
    "md5",
    "sha1",
    "sha224",
    "sha256",
    "sha384",
    "sha512",
    "ripemd160",
    "blake2b512",
    "blake2s256",
];

struct DigestObj {
    md: Md,
    done: bool,
}

fn digest_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    Ok(format!("crypto.digest {:?}", ud.to_pointer()))
}

impl mlua::UserData for DigestObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        m.add_function("update", |_, (ud, data): (AnyUserData, mlua::LuaString)| {
            let mut o = ud.borrow_mut::<DigestObj>()?;
            if o.done {
                return Err(mlua::Error::RuntimeError("digest finalized".into()));
            }
            o.md.update(&data.as_bytes());
            drop(o);
            // Engine returns self (lua_settop(1)) — chainable.
            Ok(ud)
        });
        m.add_function("final", |lua, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("digest.final", "userdata")),
            };
            let mut o = ud.borrow_mut::<DigestObj>()?;
            if o.done {
                return Err(mlua::Error::RuntimeError("digest finalized".into()));
            }
            if let Some(d) = arg_bytes(args.get(1)) {
                o.md.update(&d);
            }
            let raw = lua_truthy(args.get(2));
            let out = o.md.finish();
            o.done = true;
            if raw {
                Ok(Value::String(lua.create_string(&out)?))
            } else {
                Ok(Value::String(lua.create_string(hex_lower(&out))?))
            }
        });
        m.add_function("reset", |_, ud: AnyUserData| {
            let mut o = ud.borrow_mut::<DigestObj>()?;
            o.md.reset();
            o.done = false;
            Ok(())
        });
        m.add_function("clone", |lua, ud: AnyUserData| {
            let o = ud.borrow::<DigestObj>()?;
            lua.create_userdata(DigestObj {
                md: o.md.clone(),
                done: o.done,
            })
        });
        m.add_function("tostring", digest_tostring);
        m.add_meta_function(MetaMethod::ToString, digest_tostring);
    }
}

// ---- ciphers ---------------------------------------------------------------

use aes04::cipher::{generic_array::GenericArray, BlockDecrypt, BlockEncrypt, KeyInit};
use blake2::Digest as _;
use md5::Digest as _;

enum Bc {
    A128(aes04::Aes128),
    A192(aes04::Aes192),
    A256(aes04::Aes256),
    Des(des::Des),
    Tdes(des::TdesEde3),
    Bf(blowfish::Blowfish),
    C5(cast5::Cast5),
}

impl Bc {
    fn block(&self) -> usize {
        match self {
            Bc::A128(_) | Bc::A192(_) | Bc::A256(_) => 16,
            Bc::Des(_) | Bc::Tdes(_) | Bc::Bf(_) | Bc::C5(_) => 8,
        }
    }
    fn enc(&mut self, b: &mut [u8]) {
        match self {
            Bc::A128(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
            Bc::A192(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
            Bc::A256(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
            Bc::Des(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
            Bc::Tdes(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
            Bc::Bf(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
            Bc::C5(c) => c.encrypt_block(GenericArray::from_mut_slice(b)),
        }
    }
    fn dec(&mut self, b: &mut [u8]) {
        match self {
            Bc::A128(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
            Bc::A192(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
            Bc::A256(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
            Bc::Des(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
            Bc::Tdes(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
            Bc::Bf(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
            Bc::C5(c) => c.decrypt_block(GenericArray::from_mut_slice(b)),
        }
    }
}

#[derive(Clone, Copy, PartialEq)]
enum Mode {
    Cbc,
    Ecb,
    Cfb,
    Cfb8,
    Ofb,
    Ctr,
}

enum Sc {
    ChaLegacy(Box<chacha20::ChaCha20Legacy>),
    ChaIetf(Box<chacha20::ChaCha20>),
    Salsa(Box<salsa20::Salsa20>),
}

enum CipherKind {
    Block {
        bc: Bc,
        mode: Mode,
        /// IV/shift register (CBC/CFB/CFB8/OFB/CTR state).
        sreg: Vec<u8>,
        /// Current keystream block for the feedback modes (CFB/OFB/CTR).
        ks: Vec<u8>,
        /// Bytes of `ks` already consumed; `== block` forces a refresh.
        ks_pos: usize,
        /// Buffered partial block for padded modes.
        pending: Vec<u8>,
        pad: bool,
    },
    Stream(Sc),
}

struct CipherObj {
    name: String,
    enc: bool,
    kind: CipherKind,
    finalized: bool,
}

fn cipher_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    let o = ud.borrow::<CipherObj>()?;
    Ok(format!(
        "crypto.{} {:?}",
        if o.enc { "encrypt" } else { "decrypt" },
        ud.to_pointer()
    ))
}

impl mlua::UserData for CipherObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        m.add_function(
            "update",
            |lua, (ud, data): (AnyUserData, mlua::LuaString)| {
                let mut o = ud.borrow_mut::<CipherObj>()?;
                if o.finalized {
                    return Err(mlua::Error::RuntimeError("cipher finalized".into()));
                }
                lua.create_string(o.update(&data.as_bytes()))
            },
        );
        m.add_function("final", |lua, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("cipher.final", "userdata")),
            };
            let mut o = ud.borrow_mut::<CipherObj>()?;
            if o.finalized {
                return Err(mlua::Error::RuntimeError("cipher finalized".into()));
            }
            if let Some(d) = arg_bytes(args.get(1)) {
                let mut out = o.update(&d);
                out.extend(o.finish().map_err(mlua::Error::RuntimeError)?);
                return lua.create_string(out);
            }
            lua.create_string(o.finish().map_err(mlua::Error::RuntimeError)?)
        });
        m.add_function("tostring", cipher_tostring);
        m.add_meta_function(MetaMethod::ToString, cipher_tostring);
    }
}

impl CipherObj {
    fn update(&mut self, data: &[u8]) -> Vec<u8> {
        match &mut self.kind {
            CipherKind::Stream(s) => {
                let mut out = data.to_vec();
                match s {
                    Sc::ChaLegacy(c) => {
                        use chacha20::cipher::StreamCipher;
                        c.apply_keystream(&mut out);
                    }
                    Sc::ChaIetf(c) => {
                        use chacha20::cipher::StreamCipher;
                        c.apply_keystream(&mut out);
                    }
                    Sc::Salsa(c) => {
                        use salsa20::cipher::StreamCipher;
                        c.apply_keystream(&mut out);
                    }
                }
                out
            }
            CipherKind::Block {
                bc,
                mode,
                sreg,
                ks,
                ks_pos,
                pending,
                pad,
            } => {
                let bs = bc.block();
                let mut out = Vec::with_capacity(data.len() + bs);
                match mode {
                    // EVP's CRYPTO_cfb128_encrypt: rolling feedback register,
                    // keystream refreshed per full block.
                    Mode::Cfb => {
                        for &x in data {
                            if *ks_pos == bs {
                                *ks = sreg.clone();
                                bc.enc(ks);
                                *ks_pos = 0;
                            }
                            let y = x ^ ks[*ks_pos];
                            sreg[*ks_pos] = if self.enc { y } else { x };
                            *ks_pos += 1;
                            out.push(y);
                        }
                    }
                    // CFB8: per-byte shift register.
                    Mode::Cfb8 => {
                        for &x in data {
                            let mut k = sreg.clone();
                            bc.enc(&mut k);
                            let y = x ^ k[0];
                            sreg.remove(0);
                            sreg.push(if self.enc { y } else { x });
                            out.push(y);
                        }
                    }
                    // OFB: keystream block = E(sreg) per block boundary.
                    Mode::Ofb => {
                        for &x in data {
                            if *ks_pos == bs {
                                let mut s = sreg.clone();
                                bc.enc(&mut s);
                                *sreg = s;
                                *ks_pos = 0;
                            }
                            out.push(x ^ sreg[*ks_pos]);
                            *ks_pos += 1;
                        }
                    }
                    // CTR: keystream = E(counter), counter++ per block.
                    Mode::Ctr => {
                        for &x in data {
                            if *ks_pos == bs {
                                *ks = sreg.clone();
                                bc.enc(ks);
                                *ks_pos = 0;
                                for i in (0..sreg.len()).rev() {
                                    sreg[i] = sreg[i].wrapping_add(1);
                                    if sreg[i] != 0 {
                                        break;
                                    }
                                }
                            }
                            out.push(x ^ ks[*ks_pos]);
                            *ks_pos += 1;
                        }
                    }
                    Mode::Cbc | Mode::Ecb => {
                        pending.extend_from_slice(data);
                        let mut full = pending.len() / bs * bs;
                        // Keep one buffered block on decrypt so final can
                        // see the padding it must strip; EVP does the same
                        // by withholding the last block.
                        if !self.enc && *pad && full == pending.len() && full > 0 {
                            full -= bs;
                        }
                        if self.enc {
                            for chunk in pending[..full].chunks_mut(bs) {
                                if *mode == Mode::Cbc {
                                    for (i, b) in chunk.iter_mut().enumerate() {
                                        *b ^= sreg[i];
                                    }
                                }
                                bc.enc(chunk);
                                if *mode == Mode::Cbc {
                                    sreg.copy_from_slice(chunk);
                                }
                                out.extend_from_slice(chunk);
                            }
                        } else {
                            for chunk in pending[..full].chunks_mut(bs) {
                                let mut prev = chunk.to_vec();
                                bc.dec(chunk);
                                if *mode == Mode::Cbc {
                                    for (i, b) in chunk.iter_mut().enumerate() {
                                        *b ^= sreg[i];
                                    }
                                    std::mem::swap(&mut prev, sreg);
                                }
                                out.extend_from_slice(chunk);
                            }
                        }
                        pending.drain(..full);
                    }
                }
                out
            }
        }
    }

    fn finish(&mut self) -> Result<Vec<u8>, String> {
        self.finalized = true;
        match &mut self.kind {
            CipherKind::Stream(_) => Ok(Vec::new()),
            CipherKind::Block {
                bc,
                mode,
                sreg,
                ks: _,
                ks_pos: _,
                pending,
                pad,
            } => {
                let bs = bc.block();
                match mode {
                    Mode::Cfb | Mode::Cfb8 | Mode::Ofb | Mode::Ctr => Ok(Vec::new()),
                    Mode::Cbc | Mode::Ecb => {
                        if self.enc {
                            if !*pad && pending.len() % bs != 0 {
                                return Err("data not multiple of block length".into());
                            }
                            if *pad {
                                let n = bs - (pending.len() % bs);
                                pending.extend(std::iter::repeat(n as u8).take(n));
                            }
                            let mut last = Vec::with_capacity(pending.len());
                            for chunk in pending.chunks_mut(bs) {
                                if *mode == Mode::Cbc {
                                    for (i, b) in chunk.iter_mut().enumerate() {
                                        *b ^= sreg[i];
                                    }
                                }
                                bc.enc(chunk);
                                if *mode == Mode::Cbc {
                                    sreg.copy_from_slice(chunk);
                                }
                                last.extend_from_slice(chunk);
                            }
                            pending.clear();
                            Ok(last)
                        } else {
                            if pending.len() % bs != 0 || (pending.is_empty() && *pad) {
                                return Err("bad decrypt length".into());
                            }
                            let mut last = Vec::with_capacity(pending.len());
                            for chunk in pending.chunks_mut(bs) {
                                let mut prev = chunk.to_vec();
                                bc.dec(chunk);
                                if *mode == Mode::Cbc {
                                    for (i, b) in chunk.iter_mut().enumerate() {
                                        *b ^= sreg[i];
                                    }
                                    std::mem::swap(&mut prev, sreg);
                                }
                                last.extend_from_slice(chunk);
                            }
                            pending.clear();
                            if *pad {
                                let n = *last.last().ok_or("empty plaintext")? as usize;
                                if n == 0 || n > bs || n > last.len() {
                                    return Err("bad padding".into());
                                }
                                if last[last.len() - n..].iter().any(|&b| b as usize != n) {
                                    return Err("bad padding".into());
                                }
                                last.truncate(last.len() - n);
                            }
                            Ok(last)
                        }
                    }
                }
            }
        }
    }
}

/// `EVP_get_cipherbyname` subset. (name, key_len, iv_len, kind)
fn cipher_spec(name: &str) -> Option<(&'static str, usize, usize, CipherSpec)> {
    let n = name.to_ascii_lowercase();
    let n = n.as_str();
    Some(match n {
        "aes-128-cbc" | "aes128" => (
            "aes-128-cbc",
            16,
            16,
            CipherSpec::Block(BcKind::A128, Mode::Cbc),
        ),
        "aes-192-cbc" | "aes192" => (
            "aes-192-cbc",
            24,
            16,
            CipherSpec::Block(BcKind::A192, Mode::Cbc),
        ),
        "aes-256-cbc" | "aes256" => (
            "aes-256-cbc",
            32,
            16,
            CipherSpec::Block(BcKind::A256, Mode::Cbc),
        ),
        "aes-128-ecb" => (
            "aes-128-ecb",
            16,
            0,
            CipherSpec::Block(BcKind::A128, Mode::Ecb),
        ),
        "aes-192-ecb" => (
            "aes-192-ecb",
            24,
            0,
            CipherSpec::Block(BcKind::A192, Mode::Ecb),
        ),
        "aes-256-ecb" => (
            "aes-256-ecb",
            32,
            0,
            CipherSpec::Block(BcKind::A256, Mode::Ecb),
        ),
        "aes-128-cfb" => (
            "aes-128-cfb",
            16,
            16,
            CipherSpec::Block(BcKind::A128, Mode::Cfb),
        ),
        "aes-192-cfb" => (
            "aes-192-cfb",
            24,
            16,
            CipherSpec::Block(BcKind::A192, Mode::Cfb),
        ),
        "aes-256-cfb" => (
            "aes-256-cfb",
            32,
            16,
            CipherSpec::Block(BcKind::A256, Mode::Cfb),
        ),
        "aes-128-cfb8" => (
            "aes-128-cfb8",
            16,
            16,
            CipherSpec::Block(BcKind::A128, Mode::Cfb8),
        ),
        "aes-192-cfb8" => (
            "aes-192-cfb8",
            24,
            16,
            CipherSpec::Block(BcKind::A192, Mode::Cfb8),
        ),
        "aes-256-cfb8" => (
            "aes-256-cfb8",
            32,
            16,
            CipherSpec::Block(BcKind::A256, Mode::Cfb8),
        ),
        "aes-128-ofb" => (
            "aes-128-ofb",
            16,
            16,
            CipherSpec::Block(BcKind::A128, Mode::Ofb),
        ),
        "aes-192-ofb" => (
            "aes-192-ofb",
            24,
            16,
            CipherSpec::Block(BcKind::A192, Mode::Ofb),
        ),
        "aes-256-ofb" => (
            "aes-256-ofb",
            32,
            16,
            CipherSpec::Block(BcKind::A256, Mode::Ofb),
        ),
        "aes-128-ctr" => (
            "aes-128-ctr",
            16,
            16,
            CipherSpec::Block(BcKind::A128, Mode::Ctr),
        ),
        "aes-192-ctr" => (
            "aes-192-ctr",
            24,
            16,
            CipherSpec::Block(BcKind::A192, Mode::Ctr),
        ),
        "aes-256-ctr" => (
            "aes-256-ctr",
            32,
            16,
            CipherSpec::Block(BcKind::A256, Mode::Ctr),
        ),
        "des-cbc" => ("des-cbc", 8, 8, CipherSpec::Block(BcKind::Des, Mode::Cbc)),
        "des-ede3-cbc" | "des-ede3" => (
            "des-ede3-cbc",
            24,
            8,
            CipherSpec::Block(BcKind::Tdes, Mode::Cbc),
        ),
        "des-ecb" => ("des-ecb", 8, 0, CipherSpec::Block(BcKind::Des, Mode::Ecb)),
        "bf-cbc" | "blowfish" => ("bf-cbc", 16, 8, CipherSpec::Block(BcKind::Bf, Mode::Cbc)),
        "cast5-cbc" | "cast-cbc" => ("cast5-cbc", 16, 8, CipherSpec::Block(BcKind::C5, Mode::Cbc)),
        "chacha20" => ("chacha20", 32, 16, CipherSpec::Stream(ScKind::ChaLegacy)),
        "chacha20-ietf" => ("chacha20-ietf", 32, 12, CipherSpec::Stream(ScKind::ChaIetf)),
        "salsa20" => ("salsa20", 32, 8, CipherSpec::Stream(ScKind::Salsa)),
        _ => return None,
    })
}

enum BcKind {
    A128,
    A192,
    A256,
    Des,
    Tdes,
    Bf,
    C5,
}

enum ScKind {
    ChaLegacy,
    ChaIetf,
    Salsa,
}

enum CipherSpec {
    Block(BcKind, Mode),
    Stream(ScKind),
}

const CIPHER_NAMES: &[&str] = &[
    "aes-128-cbc",
    "aes-192-cbc",
    "aes-256-cbc",
    "aes-128-ecb",
    "aes-192-ecb",
    "aes-256-ecb",
    "aes-128-cfb",
    "aes-192-cfb",
    "aes-256-cfb",
    "aes-128-cfb8",
    "aes-192-cfb8",
    "aes-256-cfb8",
    "aes-128-ofb",
    "aes-192-ofb",
    "aes-256-ofb",
    "aes-128-ctr",
    "aes-192-ctr",
    "aes-256-ctr",
    "des-cbc",
    "des-ede3-cbc",
    "des-ecb",
    "bf-cbc",
    "cast5-cbc",
    "chacha20",
    "chacha20-ietf",
    "salsa20",
];

fn new_cipher(
    name: &str,
    key: &[u8],
    iv: Option<&[u8]>,
    padding: bool,
    enc: bool,
) -> Result<CipherObj, String> {
    let (canon, klen, ivlen, spec) =
        cipher_spec(name).ok_or_else(|| "invalid encrypt cipher".to_string())?;
    if key.len() >= 0x41 {
        return Err("invalid encrypt/decrypt key".into());
    }
    if let Some(iv) = iv {
        if iv.len() > ivlen.max(1) && ivlen > 0 {
            return Err("invalid iv length".into());
        }
    }
    let mut k = vec![0u8; klen];
    let take = key.len().min(klen);
    k[..take].copy_from_slice(&key[..take]);
    let mut v = vec![0u8; ivlen.max(16 * (ivlen == 0) as usize)];
    v.truncate(ivlen.max(1));
    if let Some(iv) = iv {
        let n = iv.len().min(v.len());
        v[..n].copy_from_slice(&iv[..n]);
    }
    let kind = match spec {
        CipherSpec::Stream(sk) => {
            let s = match sk {
                ScKind::ChaLegacy => {
                    use chacha20::cipher::{KeyIvInit, StreamCipherSeek};
                    // EVP chacha20: 16-byte iv = 8-byte LE counter || 8-byte nonce.
                    let mut nonce = [0u8; 8];
                    let mut ctr = 0u64;
                    if ivlen == 16 {
                        ctr = u64::from_le_bytes(v[..8].try_into().unwrap());
                        nonce.copy_from_slice(&v[8..16]);
                    } else {
                        nonce[..ivlen.min(8)].copy_from_slice(&v[..ivlen.min(8)]);
                    }
                    let mut c = chacha20::ChaCha20Legacy::new_from_slices(&k, &nonce)
                        .map_err(|_| "invalid chacha20 key/iv".to_string())?;
                    c.seek(ctr.wrapping_mul(64));
                    Sc::ChaLegacy(Box::new(c))
                }
                ScKind::ChaIetf => {
                    use chacha20::cipher::KeyIvInit;
                    let mut nonce = [0u8; 12];
                    nonce[..ivlen.min(12)].copy_from_slice(&v[..ivlen.min(12)]);
                    Sc::ChaIetf(Box::new(
                        chacha20::ChaCha20::new_from_slices(&k, &nonce)
                            .map_err(|_| "invalid chacha20-ietf key/iv".to_string())?,
                    ))
                }
                ScKind::Salsa => {
                    use salsa20::cipher::KeyIvInit;
                    let mut nonce = [0u8; 8];
                    nonce[..ivlen.min(8)].copy_from_slice(&v[..ivlen.min(8)]);
                    Sc::Salsa(Box::new(
                        salsa20::Salsa20::new_from_slices(&k, &nonce)
                            .map_err(|_| "invalid salsa20 key/iv".to_string())?,
                    ))
                }
            };
            CipherKind::Stream(s)
        }
        CipherSpec::Block(bk, mode) => {
            let bc = match bk {
                BcKind::A128 => Bc::A128(
                    aes04::Aes128::new_from_slice(&k).map_err(|_| "invalid aes key".to_string())?,
                ),
                BcKind::A192 => Bc::A192(
                    aes04::Aes192::new_from_slice(&k).map_err(|_| "invalid aes key".to_string())?,
                ),
                BcKind::A256 => Bc::A256(
                    aes04::Aes256::new_from_slice(&k).map_err(|_| "invalid aes key".to_string())?,
                ),
                BcKind::Des => Bc::Des(
                    des::Des::new_from_slice(&k[..8]).map_err(|_| "invalid des key".to_string())?,
                ),
                BcKind::Tdes => Bc::Tdes(
                    des::TdesEde3::new_from_slice(&k[..24])
                        .map_err(|_| "invalid 3des key".to_string())?,
                ),
                BcKind::Bf => Bc::Bf(
                    blowfish::Blowfish::new_from_slice(&k)
                        .map_err(|_| "invalid bf key".to_string())?,
                ),
                BcKind::C5 => Bc::C5(
                    cast5::Cast5::new_from_slice(&k)
                        .map_err(|_| "invalid cast5 key".to_string())?,
                ),
            };
            let bs = bc.block();
            let mut sreg = vec![0u8; bs];
            if ivlen > 0 {
                let n = ivlen.min(bs);
                sreg[..n].copy_from_slice(&v[..n]);
            }
            CipherKind::Block {
                bc,
                mode,
                sreg,
                ks: Vec::new(),
                // Start "exhausted" so the first byte triggers a refresh.
                ks_pos: bs,
                pending: Vec::new(),
                pad: padding,
            }
        }
    };
    Ok(CipherObj {
        name: canon.to_string(),
        enc,
        kind,
        finalized: false,
    })
}

// ---- hmac ------------------------------------------------------------------

struct HmacObj {
    md_name: String,
    inner: Md,
    outer_pad: Vec<u8>,
    done: bool,
}

fn hmac_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    Ok(format!("crypto.hmac {:?}", ud.to_pointer()))
}

impl mlua::UserData for HmacObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        m.add_function("update", |_, (ud, data): (AnyUserData, mlua::LuaString)| {
            let mut o = ud.borrow_mut::<HmacObj>()?;
            if o.done {
                return Err(mlua::Error::RuntimeError("hmac finalized".into()));
            }
            o.inner.update(&data.as_bytes());
            drop(o);
            Ok(ud)
        });
        m.add_function("final", |lua, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("hmac.final", "userdata")),
            };
            let mut o = ud.borrow_mut::<HmacObj>()?;
            if o.done {
                return Err(mlua::Error::RuntimeError("hmac finalized".into()));
            }
            if let Some(d) = arg_bytes(args.get(1)) {
                o.inner.update(&d);
            }
            let raw = lua_truthy(args.get(2));
            let out = o.finish();
            o.done = true;
            if raw {
                Ok(Value::String(lua.create_string(&out)?))
            } else {
                Ok(Value::String(lua.create_string(hex_lower(&out))?))
            }
        });
        m.add_function("reset", |_, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("hmac.reset", "userdata")),
            };
            let key = arg_bytes(args.get(1)).unwrap_or_default();
            let mut o = ud.borrow_mut::<HmacObj>()?;
            o.reset(&key).map_err(mlua::Error::RuntimeError)
        });
        m.add_function("clone", |lua, ud: AnyUserData| {
            let o = ud.borrow::<HmacObj>()?;
            lua.create_userdata(HmacObj {
                md_name: o.md_name.clone(),
                inner: o.inner.clone(),
                outer_pad: o.outer_pad.clone(),
                done: o.done,
            })
        });
        m.add_function("tostring", hmac_tostring);
        m.add_meta_function(MetaMethod::ToString, hmac_tostring);
    }
}

impl HmacObj {
    fn new(name: &str, key: &[u8]) -> Result<HmacObj, String> {
        let mut md = md_by_name(name).ok_or_else(|| "invalid digest type".to_string())?;
        let bs = md.block_size();
        let mut k = key.to_vec();
        if k.len() > bs {
            let mut h = md_by_name(name).unwrap();
            h.update(&k);
            k = h.finish();
        }
        k.resize(bs, 0);
        let ipad: Vec<u8> = k.iter().map(|b| b ^ 0x36).collect();
        let opad: Vec<u8> = k.iter().map(|b| b ^ 0x5c).collect();
        md.update(&ipad);
        Ok(HmacObj {
            md_name: md.name().to_string(),
            inner: md,
            outer_pad: opad,
            done: false,
        })
    }
    fn finish(&mut self) -> Vec<u8> {
        let ihash = self.inner.finish();
        let mut o = md_by_name(&self.md_name).expect("live md");
        o.update(&self.outer_pad);
        o.update(&ihash);
        o.finish()
    }
    fn reset(&mut self, key: &[u8]) -> Result<(), String> {
        *self = HmacObj::new(&self.md_name.clone(), key)?;
        Ok(())
    }
}

// ---- module ----------------------------------------------------------------

fn crypto_module(lua: &Lua) -> mlua::Result<Table> {
    let t = lua.create_table()?;

    t.set(
        "list",
        lua.create_function(|_, args: MultiValue| {
            // luaL_checkoption over {"ciphers","digests"} — required arg.
            let which = arg_bytes(args.get(0))
                .ok_or_else(|| bad_arg("crypto.list", "expected 'ciphers' or 'digests'"))?;
            let names: &[&str] = match which.as_slice() {
                b"ciphers" => CIPHER_NAMES,
                b"digests" => DIGEST_NAMES,
                _ => return Err(bad_arg("crypto.list", "invalid option")),
            };
            Ok(names.iter().map(|s| s.to_string()).collect::<Vec<_>>())
        })?,
    )?;
    t.set(
        "hex",
        lua.create_function(|_, args: MultiValue| {
            let b = arg_bytes(args.get(0)).unwrap_or_default();
            Ok(hex_lower(&b))
        })?,
    )?;

    // digest ctor table: __call -> one-shot digest(name,data,raw?);
    // new(name) -> object; object methods re-exported on the table.
    let digest_ctor = lua.create_table()?;
    digest_ctor.set(
        "new",
        lua.create_function(move |lua, args: MultiValue| {
            let name =
                arg_bytes(args.get(0)).ok_or_else(|| bad_arg("digest.new", "digest name"))?;
            let name = String::from_utf8_lossy(&name).into_owned();
            let md =
                md_by_name(&name).ok_or_else(|| bad_arg("digest.new", "invalid digest type"))?;
            lua.create_userdata(DigestObj { md, done: false })
        })?,
    )?;
    // Object methods re-exported on the ctor table (engine's digest.ns).
    {
        let proto = lua.create_userdata(DigestObj {
            md: md_by_name("sha256").unwrap(),
            done: false,
        })?;
        let mt = proto.metatable()?;
        let index: Table = mt.get("__index")?;
        for n in ["update", "reset", "clone"] {
            let f: Function = index.get(n)?;
            digest_ctor.set(n, f)?;
        }
    }
    let digest_call = {
        let ctor = digest_ctor.clone();
        lua.create_function(move |lua, args: MultiValue| {
            // crypto.digest(name, data, raw?) — __call skips arg1 (the table).
            let new_fn: Function = ctor.get("new")?;
            let ud: AnyUserData = new_fn.call(MultiValue::from_vec(vec![args
                .get(1)
                .cloned()
                .unwrap_or(Value::Nil)]))?;
            let mt = ud.metatable()?;
            let index: Table = mt.get("__index")?;
            if let Some(d) = arg_bytes(args.get(2)) {
                let update: Function = index.get("update")?;
                update.call::<AnyUserData>((ud.clone(), lua.create_string(&d)?))?;
            }
            let raw = args.get(3).cloned().unwrap_or(Value::Nil);
            let final_fn: Function = index.get("final")?;
            let out: Value = final_fn.call((ud, Value::Nil, raw))?;
            Ok(out)
        })
    }?;
    let dm = lua.create_table()?;
    dm.set("__call", digest_call)?;
    digest_ctor.set_metatable(Some(dm))?;
    t.set("digest", digest_ctor)?;

    // encrypt/decrypt ctor tables: new(name,key,iv?,pad?) -> object.
    for enc in [true, false] {
        let label = if enc { "encrypt" } else { "decrypt" };
        let ctor = lua.create_table()?;
        ctor.set(
            "new",
            lua.create_function(move |lua, args: MultiValue| {
                let name =
                    arg_bytes(args.get(0)).ok_or_else(|| bad_arg("cipher.new", "cipher name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let key = arg_bytes(args.get(1)).ok_or_else(|| bad_arg("cipher.new", "key"))?;
                let iv = arg_bytes(args.get(2));
                // v27: padding defaults true unless arg4 present and falsy.
                let pad = match args.get(3) {
                    None => true,
                    v => lua_truthy(v),
                };
                let obj = new_cipher(&name, &key, iv.as_deref(), pad, enc)
                    .map_err(mlua::Error::RuntimeError)?;
                lua.create_userdata(obj)
            })?,
        )?;
        // __call(cipher, data, key, iv, pad?) — one-shot update+final.
        {
            let call = lua.create_function(move |_, args: MultiValue| {
                let name =
                    arg_bytes(args.get(1)).ok_or_else(|| bad_arg("cipher", "cipher name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let data = arg_bytes(args.get(2)).ok_or_else(|| bad_arg("cipher", "data"))?;
                let key = arg_bytes(args.get(3)).ok_or_else(|| bad_arg("cipher", "key"))?;
                let iv = arg_bytes(args.get(4));
                let pad = match args.get(5) {
                    None => true,
                    v => lua_truthy(v),
                };
                let mut obj = new_cipher(&name, &key, iv.as_deref(), pad, enc)
                    .map_err(mlua::Error::RuntimeError)?;
                let mut out = obj.update(&data);
                out.extend(obj.finish().map_err(mlua::Error::RuntimeError)?);
                Ok(out)
            })?;
            let cm = lua.create_table()?;
            cm.set("__call", call)?;
            ctor.set_metatable(Some(cm))?;
        }
        t.set(label, ctor)?;
    }

    // hmac table: new(digest, key[, flag]) -> object.
    let hmac = lua.create_table()?;
    {
        hmac.set(
            "new",
            lua.create_function(move |lua, args: MultiValue| {
                let name =
                    arg_bytes(args.get(0)).ok_or_else(|| bad_arg("hmac.new", "digest name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let key = arg_bytes(args.get(1)).unwrap_or_default();
                let obj = HmacObj::new(&name, &key).map_err(mlua::Error::RuntimeError)?;
                lua.create_userdata(obj)
            })?,
        )?;
    }
    t.set("hmac", hmac)?;

    // rand table.
    let rand = lua.create_table()?;
    rand.set(
        "bytes",
        lua.create_function(|lua, n: i64| {
            let mut b = vec![0u8; n.max(0) as usize];
            crate::ssr::rand_bytes(&mut b);
            lua.create_string(b)
        })?,
    )?;
    rand.set(
        "pseudo_bytes",
        lua.create_function(|lua, n: i64| {
            let mut b = vec![0u8; n.max(0) as usize];
            crate::ssr::rand_bytes(&mut b);
            lua.create_string(b)
        })?,
    )?;
    rand.set("status", lua.create_function(|_, _: MultiValue| Ok(true))?)?;
    for n in ["add", "seed", "load", "write", "cleanup"] {
        rand.set(n, lua.create_function(|_, _: MultiValue| Ok(()))?)?;
    }
    t.set("rand", rand)?;

    // Asymmetric/cert surface — present in the engine; this build reports an
    // honest Lua error rather than faking EVP semantics.
    for name in ["sign", "verify", "x509_cert", "pkey", "x509", "x509_ca"] {
        let stub = lua.create_table()?;
        for m in [
            "new",
            "generate",
            "read",
            "from_pem",
            "add_pem",
            "verify_pem",
        ] {
            let msg = format!("crypto.{name}.{m} not supported in this build");
            stub.set(
                m,
                lua.create_function(move |_, _: MultiValue| {
                    Err::<(), _>(mlua::Error::RuntimeError(msg.clone()))
                })?,
            )?;
        }
        t.set(name, stub)?;
    }
    Ok(t)
}

// ---------------------------------------------------------------------------
// Callback dispatch — the engine's backendExecuteMethod + supports/handshake.
// ---------------------------------------------------------------------------

/// What `backendExecuteMethod` produces. `Passthrough` = return the input
/// untouched (missing fn or pcall error); `Nil` = the callback returned no
/// data (engine returns nil — the caller delivers nothing, keeps going).
enum CbOut {
    Passthrough,
    Nil,
    Data(Vec<u8>),
}

struct Cb {
    code: i64,
    out: CbOut,
}

fn lua_exec(lua: &Lua, ctx: &Arc<LuaCtx>, name: &str, data: &[u8]) -> Cb {
    let f: Value = match lua.globals().get(name) {
        Ok(v) => v,
        Err(_) => {
            return Cb {
                code: 0,
                out: CbOut::Passthrough,
            }
        }
    };
    let Value::Function(f) = f else {
        return Cb {
            code: 0,
            out: CbOut::Passthrough,
        };
    };
    let arg = match lua.create_string(data) {
        Ok(s) => s,
        Err(_) => {
            return Cb {
                code: 0,
                out: CbOut::Passthrough,
            }
        }
    };
    let res: mlua::Result<MultiValue> = f.call((LightUserData(ctx_ptr(ctx)), arg));
    let res = match res {
        Ok(r) => r,
        Err(e) => {
            eprintln!("backend lua error code: {e}");
            return Cb {
                code: 0,
                out: CbOut::Passthrough,
            };
        }
    };
    let code = arg_int(res.get(0));
    let out = match arg_bytes(res.get(1)) {
        Some(d) if !d.is_empty() => CbOut::Data(d),
        _ => CbOut::Nil,
    };
    let _ = lua.gc_collect();
    Cb { code, out }
}

fn lua_on_flags(lua: &Lua, ctx: &Arc<LuaCtx>) -> i64 {
    let f: Value = match lua.globals().get("wa_lua_on_flags_cb") {
        Ok(v) => v,
        Err(_) => return 0,
    };
    let Value::Function(f) = f else { return 0 };
    match f.call::<Value>(LightUserData(ctx_ptr(ctx))) {
        Ok(v) => arg_int(Some(&v)),
        Err(e) => {
            eprintln!("backend lua error code: {e}");
            0
        }
    }
}

fn lua_on_handshake(lua: &Lua, ctx: &Arc<LuaCtx>) -> bool {
    // Missing callback or error -> true (the engine logs and proceeds).
    let f: Value = match lua.globals().get("wa_lua_on_handshake_cb") {
        Ok(v) => v,
        Err(_) => return true,
    };
    let Value::Function(f) = f else { return true };
    match f.call::<Value>(LightUserData(ctx_ptr(ctx))) {
        Ok(Value::Boolean(b)) => b,
        Ok(Value::Nil) => false,
        Ok(_) => true, // lua_toboolean: anything non-nil/non-false is true
        Err(e) => {
            eprintln!("backend lua error code: {e}");
            true
        }
    }
}

fn new_uuid() -> String {
    let mut b = [0u8; 16];
    crate::ssr::rand_bytes(&mut b);
    b[6] = (b[6] & 0x0f) | 0x40;
    b[8] = (b[8] & 0x3f) | 0x80;
    format!(
        "{:02x}{:02x}{:02x}{:02x}-{:02x}{:02x}-{:02x}{:02x}-{:02x}{:02x}-{:02x}{:02x}{:02x}{:02x}{:02x}{:02x}",
        b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7], b[8], b[9], b[10], b[11], b[12], b[13],
        b[14], b[15]
    )
    .to_uppercase()
}

// ---------------------------------------------------------------------------
// Backend + stream.
// ---------------------------------------------------------------------------

pub struct LuaBackend {
    srv: Server,
    vm: Arc<Mutex<Lua>>,
}

pub fn new(srv: &Server) -> Result<Box<dyn Backend>, String> {
    if srv.path.is_empty() {
        return Err("Lua needs a script (\"path\")".into());
    }
    let vm = vm_for(srv)?;
    Ok(Box::new(LuaBackend {
        srv: srv.clone(),
        vm,
    }))
}

fn lock_vm(vm: &Arc<Mutex<Lua>>) -> MutexGuard<'_, Lua> {
    vm.lock().expect("lua vm poisoned")
}

impl LuaBackend {
    /// Drain the `backend.write` injection queue onto the socket — bytes the
    /// script emitted inside the last callback, ahead of the callback result.
    fn drain_inject(ctx: &Arc<LuaCtx>, s: &mut dyn Stream) -> io::Result<()> {
        let mut q = ctx.inject.lock().expect("lua inject");
        if q.is_empty() {
            return Ok(());
        }
        let d = std::mem::take(&mut *q);
        drop(q);
        s.write_all(&d)?;
        s.flush()
    }
}

impl Backend for LuaBackend {
    fn name(&self) -> &str {
        "DLWLuaBackend"
    }

    fn dial(&self, target: &str) -> io::Result<Box<dyn Stream>> {
        let (host, port) = target.rsplit_once(':').ok_or_else(|| {
            io::Error::new(io::ErrorKind::InvalidInput, "target must be host:port")
        })?;
        let port: u16 = port
            .parse()
            .map_err(|_| io::Error::new(io::ErrorKind::InvalidInput, "bad port"))?;

        // backendConnectWithHost:onPort:isConnect:
        let ctx = Arc::new(LuaCtx {
            flags: AtomicI64::new(0),
            counter: AtomicI64::new(0),
            uid: new_uuid(),
            host: host.to_string(),
            port,
            is_connect: true,
            method: self.srv.method.clone(),
            password: self.srv.password.clone(),
            inject: Mutex::new(Vec::new()),
            scratch: Mutex::new(None),
        });

        let tcp = TcpStream::connect((self.srv.host.as_str(), self.srv.port))?;
        tcp.set_nodelay(true).ok();

        // on_flags under the lock; SUPPORT.TLS -> flags |= 0x10.
        {
            let lua = lock_vm(&self.vm);
            let supports = lua_on_flags(&lua, &ctx);
            if supports & 1 != 0 {
                ctx.flags.fetch_or(0x10, Ordering::Relaxed);
            }
        }

        // backendTlsSettings: flags&0x10 -> wrap with the server's TLS dict.
        let mut sock: Box<dyn Stream> = if ctx.flags.load(Ordering::Relaxed) & 0x10 != 0 {
            let sni = if self.srv.sni.is_empty() {
                self.srv.host.clone()
            } else {
                self.srv.sni.clone()
            };
            if self.srv.allow_insecure {
                Box::new(tls::connect_with(
                    tcp,
                    &sni,
                    Arc::new(rustls::RootCertStore::empty()),
                    &[],
                    true,
                )?)
            } else {
                if self.srv.cert.is_empty() {
                    return Err(io::Error::new(
                        io::ErrorKind::InvalidInput,
                        "lua: script requested TLS but server has no pinned cert (cert=)",
                    ));
                }
                let roots = Arc::new(tls::pinned_roots(&self.srv.cert)?);
                Box::new(tls::connect(tcp, &sni, roots)?)
            }
        } else {
            Box::new(TcpStreamBox(tcp))
        };

        // backendHandshake — runs over the (possibly TLS-wrapped) socket.
        let ok = {
            let lua = lock_vm(&self.vm);
            lua_on_handshake(&lua, &ctx)
        };
        Self::drain_inject(&ctx, &mut *sock)?;
        if !ok {
            return Err(io::Error::new(
                io::ErrorKind::ConnectionAborted,
                "lua: handshake callback rejected",
            ));
        }

        Ok(Box::new(LuaStream {
            inner: Mutex::new(Inner {
                s: sock,
                out: std::collections::VecDeque::new(),
                fin: false,
            }),
            vm: self.vm.clone(),
            ctx,
        }))
    }
}

struct Inner {
    s: Box<dyn Stream>,
    /// Transformed-downlink bytes produced but not yet consumed by Read.
    out: std::collections::VecDeque<u8>,
    fin: bool,
}

pub struct LuaStream {
    inner: Mutex<Inner>,
    vm: Arc<Mutex<Lua>>,
    ctx: Arc<LuaCtx>,
}

impl LuaStream {
    /// Feed one wire chunk through `wa_lua_on_read_cb`; appends deliverable
    /// bytes to `inner.out`. Returns Ok(keep) — false means the engine's
    /// state-2/close path.
    fn feed_read(&self, inner: &mut Inner, chunk: &[u8]) -> io::Result<()> {
        self.ctx.flags.fetch_or(1, Ordering::Relaxed);
        if self.ctx.flags.load(Ordering::Relaxed) & 4 != 0 {
            inner.out.extend(chunk.iter().copied());
            return Ok(());
        }
        let cb = {
            let lua = lock_vm(&self.vm);
            if lua_on_flags(&lua, &self.ctx) & 4 != 0 {
                inner.out.extend(chunk.iter().copied());
                return Ok(());
            }
            lua_exec(&lua, &self.ctx, "wa_lua_on_read_cb", chunk)
        };
        match cb.out {
            CbOut::Passthrough => inner.out.extend(chunk.iter().copied()),
            CbOut::Nil => {}
            CbOut::Data(d) => inner.out.extend(d.iter().copied()),
        }
        match cb.code {
            // RESULT.ERROR/CLOSE -> state bit 2: the relay delivers the
            // transformed bytes then closes the socket (no error surfaces).
            -1 | 2 => {
                inner.fin = true;
            }
            3 => {
                // state 4: discard output, re-run the handshake callback.
                inner.out.clear();
                let ok = {
                    let lua = lock_vm(&self.vm);
                    lua_on_handshake(&lua, &self.ctx)
                };
                if !ok {
                    return Err(io::Error::new(
                        io::ErrorKind::ConnectionAborted,
                        "lua: handshake callback rejected",
                    ));
                }
                LuaBackend::drain_inject(&self.ctx, &mut *inner.s)?;
            }
            4 => {
                self.ctx.flags.fetch_or(4, Ordering::Relaxed);
            }
            _ => {}
        }
        Ok(())
    }

    fn transform_write(&self, inner: &mut Inner, data: &[u8]) -> io::Result<()> {
        if self.ctx.flags.load(Ordering::Relaxed) & 2 != 0 {
            inner.s.write_all(data)?;
            return inner.s.flush();
        }
        let cb = {
            let lua = lock_vm(&self.vm);
            if lua_on_flags(&lua, &self.ctx) & 2 != 0 {
                inner.s.write_all(data)?;
                return inner.s.flush();
            }
            lua_exec(&lua, &self.ctx, "wa_lua_on_write_cb", data)
        };
        if cb.code == 4 {
            self.ctx.flags.fetch_or(2, Ordering::Relaxed);
        }
        // Inject first — the script emitted those bytes during the callback,
        // before its transformed result exists.
        LuaBackend::drain_inject(&self.ctx, &mut *inner.s)?;
        match cb.out {
            CbOut::Passthrough => inner.s.write_all(data)?,
            CbOut::Nil => {}
            CbOut::Data(d) => inner.s.write_all(&d)?,
        }
        inner.s.flush()
    }
}

impl Read for LuaStream {
    fn read(&mut self, buf: &mut [u8]) -> io::Result<usize> {
        let mut inner = self.inner.lock().expect("lua stream");
        loop {
            if !inner.out.is_empty() {
                let n = inner.out.len().min(buf.len());
                for b in &mut buf[..n] {
                    *b = inner.out.pop_front().unwrap();
                }
                return Ok(n);
            }
            if inner.fin {
                return Ok(0);
            }
            let mut chunk = [0u8; 16384];
            let n = match inner.s.read(&mut chunk) {
                Ok(0) => {
                    inner.fin = true;
                    return Ok(0);
                }
                Ok(n) => n,
                Err(e) if e.kind() == io::ErrorKind::WouldBlock && inner.out.is_empty() => {
                    return Err(e)
                }
                Err(e) => return Err(e),
            };
            self.feed_read(&mut inner, &chunk[..n])?;
        }
    }
}

impl Write for LuaStream {
    fn write(&mut self, buf: &[u8]) -> io::Result<usize> {
        let mut inner = self.inner.lock().expect("lua stream");
        self.transform_write(&mut inner, buf)?;
        Ok(buf.len())
    }
    fn flush(&mut self) -> io::Result<()> {
        let mut inner = self.inner.lock().expect("lua stream");
        LuaBackend::drain_inject(&self.ctx, &mut *inner.s)?;
        inner.s.flush()
    }
}

impl Stream for LuaStream {
    fn dup(&self) -> io::Result<Box<dyn Stream>> {
        Err(io::Error::new(
            io::ErrorKind::Unsupported,
            "lua stream is not dupable",
        ))
    }
    fn shutdown_write(&self) -> io::Result<()> {
        self.inner.lock().expect("lua stream").s.shutdown_write()
    }
    fn set_nonblocking(&self, on: bool) -> io::Result<()> {
        self.inner.lock().expect("lua stream").s.set_nonblocking(on)
    }
    fn poll_socket(&self) -> Option<crate::poller::Socket> {
        self.inner.lock().expect("lua stream").s.poll_socket()
    }
    fn wants_write(&self) -> bool {
        self.inner.lock().expect("lua stream").s.wants_write()
            || !self.ctx.inject.lock().expect("lua inject").is_empty()
    }
    fn shareable_across_threads(&self) -> bool {
        self.inner
            .lock()
            .expect("lua stream")
            .s
            .shareable_across_threads()
    }
}

// ---------------------------------------------------------------------------

#[cfg(test)]
mod tests {
    use super::*;
    use std::sync::Mutex as StdMutex;

    fn test_vm(script: &str) -> Arc<Mutex<Lua>> {
        let lua = Lua::new();
        register_modules(&lua).unwrap();
        let settings = lua.create_table().unwrap();
        settings.set("user", "u").unwrap();
        settings.set("password", "p").unwrap();
        settings.set("method", "m").unwrap();
        lua.globals().set("settings", settings).unwrap();
        if !script.is_empty() {
            lua.load(script).set_name("test.lua").exec().unwrap();
        }
        Arc::new(Mutex::new(lua))
    }

    fn ctx() -> Arc<LuaCtx> {
        Arc::new(LuaCtx {
            flags: AtomicI64::new(0),
            counter: AtomicI64::new(0),
            uid: "TEST-UUID".into(),
            host: "example.com".into(),
            port: 443,
            is_connect: true,
            method: "aes-256-cfb".into(),
            password: "secret".into(),
            inject: Mutex::new(Vec::new()),
            scratch: Mutex::new(None),
        })
    }

    /// The binary embeds "Lua 5.3" — the vendored VM must match exactly.
    #[test]
    fn vm_is_lua_5_3() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        let v: String = vm.globals().get("_VERSION").unwrap();
        assert_eq!(v, "Lua 5.3");
        // All four vendored modules registered as globals (requiref glb=1).
        for m in ["http", "crypto", "network", "backend"] {
            assert!(
                matches!(vm.globals().get::<Value>(m).unwrap(), Value::Table(_)),
                "missing global module {m}"
            );
            assert!(
                matches!(
                    vm.globals()
                        .get::<Table>("package")
                        .unwrap()
                        .get::<Table>("loaded")
                        .unwrap()
                        .get::<Value>(m)
                        .unwrap(),
                    Value::Table(_)
                ),
                "missing package.loaded.{m}"
            );
        }
    }

    #[test]
    fn http_is_http_request() {
        assert_eq!(is_http_request(b"GET / HTTP/1.1\r\n"), 1);
        assert_eq!(is_http_request(b"POST /a/b HTTP/1.0\r\n"), 1);
        assert_eq!(is_http_request(b"GET / HTTP/1.1\n"), 0);
        assert_eq!(is_http_request(b"GET / HTTP/2.0\r\n"), 0);
        assert_eq!(is_http_request(b"GETTER / HTTP/1.1\r\n"), 0);
        assert_eq!(is_http_request(b"OPTIONS * HTTP/1.1\r\n"), 1);
        assert_eq!(is_http_request(b"\x01\x05\x00\x01"), 0);
    }

    #[test]
    fn vm_script_and_settings() {
        let vm = test_vm("x = settings.user .. settings.password .. settings.method");
        let lua = vm.lock().unwrap();
        let x: String = lua.globals().get("x").unwrap();
        assert_eq!(x, "upm");
        let http: Table = lua.globals().get("http").unwrap();
        let f: Function = http.get("is_http_request").unwrap();
        let r: i64 = f.call("GET / HTTP/1.1\r\n").unwrap();
        assert_eq!(r, 1);
    }

    #[test]
    fn network_byteorder() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        lua.load(
            r#"
            a = network.htons(0x1234)
            b = network.htonl(0x11223344)
            c = network.ntohs(a)
            d = network.ntohl(b)
            "#,
        )
        .exec()
        .unwrap();
        let g = lua.globals();
        assert_eq!(
            g.get::<mlua::LuaString>("a").unwrap().as_bytes().as_ref(),
            &[0x12, 0x34]
        );
        assert_eq!(g.get::<i64>("c").unwrap(), 0x1234);
        assert_eq!(g.get::<i64>("d").unwrap(), 0x11223344);
    }

    #[test]
    fn backend_accessors() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        let c = ctx();
        let backend: Table = lua.globals().get("backend").unwrap();
        let lud = LightUserData(ctx_ptr(&c));

        let f: Function = backend.get("get_uuid").unwrap();
        let s: String = f.call(lud).unwrap();
        assert_eq!(s, "TEST-UUID");

        let f: Function = backend.get("get_proxy_type").unwrap();
        assert_eq!(f.call::<i64>(lud).unwrap(), 3);

        let f: Function = backend.get("get_address_type").unwrap();
        assert_eq!(f.call::<i64>(lud).unwrap(), 3);
        let f: Function = backend.get("get_address_port").unwrap();
        assert_eq!(f.call::<i64>(lud).unwrap(), 443);
        let f: Function = backend.get("get_method_bytes").unwrap();
        assert_eq!(f.call::<String>(lud).unwrap(), "aes-256-cfb");

        // set_flags with 2 args, then read back with 1.
        let f: Function = backend.get("set_flags").unwrap();
        let r: i64 = f.call((lud, 7_i64)).unwrap();
        assert_eq!(r, 7);
        let f: Function = backend.get("get_flags").unwrap();
        assert_eq!(f.call::<i64>(lud).unwrap(), 7);

        // get_flags with 2 args also sets (shared impl).
        let f: Function = backend.get("get_flags").unwrap();
        assert_eq!(f.call::<i64>((lud, 9_i64)).unwrap(), 9);

        // backend.write queues inject bytes.
        let f: Function = backend.get("write").unwrap();
        f.call::<()>((lud, "X")).unwrap();
        assert_eq!(*c.inject.lock().unwrap(), b"X");
    }

    #[test]
    fn crypto_digest_one_shot() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        lua.load(
            r#"
            h1 = crypto.digest("sha256", "abc")
            h2 = crypto.hex("\0\1\254")
            ok = crypto.digest("sha256", "abc", true)
            "#,
        )
        .exec()
        .unwrap();
        let g = lua.globals();
        assert_eq!(
            g.get::<String>("h1").unwrap(),
            "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
        );
        assert_eq!(g.get::<String>("h2").unwrap(), "0001fe");
        assert_eq!(g.get::<mlua::LuaString>("ok").unwrap().as_bytes().len(), 32);
    }

    #[test]
    fn crypto_digest_object_chain() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        lua.load(
            r#"
            d = crypto.digest.new("sha1")
            r = d:update("a"):update("b"):update("c"):final()
            "#,
        )
        .exec()
        .unwrap();
        let g = lua.globals();
        assert_eq!(
            g.get::<String>("r").unwrap(),
            "a9993e364706816aba3e25717850c26c9cd0d89d"
        );
    }

    #[test]
    fn crypto_hmac() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        lua.load(
            r#"
            h = crypto.hmac.new("sha256", "key")
            r = h:update("The quick brown fox jumps over the lazy dog"):final()
            "#,
        )
        .exec()
        .unwrap();
        let g = lua.globals();
        assert_eq!(
            g.get::<String>("r").unwrap(),
            "f7bc83f430538424b13298e6aa6fb143ef4d59a14946175997479dbc2d1a3cd8"
        );
    }

    #[test]
    fn crypto_aes_cbc_roundtrip() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        lua.load(
            r#"
            key = "0123456789abcdef"
            iv  = "fedcba9876543210"
            e = crypto.encrypt.new("aes-128-cbc", key, iv)
            ct = e:update("hello world!!!!")          -- 15 bytes, buffered
            ct = ct .. e:update("!")                   -- completes block
            ct = ct .. e:final()
            d = crypto.decrypt.new("aes-128-cbc", key, iv)
            pt = d:update(ct) .. d:final()
            "#,
        )
        .exec()
        .unwrap();
        let g = lua.globals();
        assert_eq!(g.get::<String>("pt").unwrap(), "hello world!!!!!");
        assert_eq!(g.get::<mlua::LuaString>("ct").unwrap().as_bytes().len(), 32);
    }

    #[test]
    fn crypto_aes_ctr() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        // AES-128-CTR NIST-ish check: key=2b7e151628aed2a6abf7158809cf4f3c
        // iv = f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff — but our iv is raw bytes;
        // run update/final symmetry: enc(dec(x)) == x for stream modes.
        lua.load(
            r#"
            e = crypto.encrypt.new("aes-128-ctr", "k", "i")
            d = crypto.decrypt.new("aes-128-ctr", "k", "i")
            ct = e:update("stream-data-1234") .. e:final()
            pt = d:update(ct) .. d:final()
            "#,
        )
        .exec()
        .unwrap();
        assert_eq!(
            lua.globals().get::<String>("pt").unwrap(),
            "stream-data-1234"
        );
    }

    #[test]
    fn crypto_rand_and_errors() {
        let vm = test_vm("");
        let lua = vm.lock().unwrap();
        lua.load(
            r#"
            rb = crypto.rand.bytes(33)
            st = crypto.rand.status()
            bad = pcall(function() crypto.digest.new("nosuchmd") end)
            "#,
        )
        .exec()
        .unwrap();
        let g = lua.globals();
        assert_eq!(g.get::<mlua::LuaString>("rb").unwrap().as_bytes().len(), 33);
        assert!(g.get::<bool>("st").unwrap());
        assert_eq!(g.get::<bool>("bad").unwrap(), false);
    }

    #[test]
    fn callback_dispatch_conventions() {
        let vm = test_vm(
            r#"
            function wa_lua_on_flags_cb(ctx) return 1 end
            function wa_lua_on_write_cb(ctx, data)
                return backend.RESULT.DIRECT, data .. "!"
            end
            function wa_lua_on_read_cb(ctx, data)
                return backend.RESULT.SUCCESS, "<" .. data .. ">"
            end
            function wa_lua_on_handshake_cb(ctx) return true end
            "#,
        );
        let c = ctx();
        {
            let lua = vm.lock().unwrap();
            assert_eq!(lua_on_flags(&lua, &c), 1);
            assert!(lua_on_handshake(&lua, &c));
            let w = lua_exec(&lua, &c, "wa_lua_on_write_cb", b"abc");
            assert_eq!(w.code, 4);
            match w.out {
                CbOut::Data(d) => assert_eq!(d, b"abc!"),
                _ => panic!("expected data"),
            }
            let r = lua_exec(&lua, &c, "wa_lua_on_read_cb", b"xyz");
            assert_eq!(r.code, 0);
            match r.out {
                CbOut::Data(d) => assert_eq!(d, b"<xyz>"),
                _ => panic!("expected data"),
            }
        }
    }

    #[test]
    fn callback_missing_passthrough() {
        let vm = test_vm("");
        let c = ctx();
        let lua = vm.lock().unwrap();
        assert_eq!(lua_on_flags(&lua, &c), 0);
        assert!(lua_on_handshake(&lua, &c));
        let r = lua_exec(&lua, &c, "wa_lua_on_read_cb", b"data");
        assert!(matches!(r.out, CbOut::Passthrough));
        assert_eq!(r.code, 0);
    }

    #[test]
    fn callback_error_passthrough() {
        let vm = test_vm("function wa_lua_on_write_cb() error('boom') end");
        let c = ctx();
        let lua = vm.lock().unwrap();
        let r = lua_exec(&lua, &c, "wa_lua_on_write_cb", b"data");
        assert!(matches!(r.out, CbOut::Passthrough));
    }

    #[test]
    fn empty_data_return_is_nil() {
        let vm = test_vm("function wa_lua_on_read_cb() return 0, '' end");
        let c = ctx();
        let lua = vm.lock().unwrap();
        let r = lua_exec(&lua, &c, "wa_lua_on_read_cb", b"data");
        assert!(matches!(r.out, CbOut::Nil));
    }

    static SCRIPT_LOCK: StdMutex<()> = StdMutex::new(());

    #[test]
    fn stream_end_to_end() {
        let _g = SCRIPT_LOCK.lock().unwrap();
        // Passthrough script: transforms write with prefix, read echoes.
        let vm = test_vm(
            r#"
            function wa_lua_on_write_cb(ctx, d) return 0, "W:" .. d end
            function wa_lua_on_read_cb(ctx, d) return 0, "R:" .. d end
            "#,
        );
        // in-memory pipe via a local TCP pair
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let client = TcpStream::connect(("127.0.0.1", port)).unwrap();
        let (server, _) = listener.accept().unwrap();
        client.set_nonblocking(false).unwrap();
        let ctx = ctx();
        let mut ls = LuaStream {
            inner: Mutex::new(Inner {
                s: Box::new(TcpStreamBox(client)),
                out: std::collections::VecDeque::new(),
                fin: false,
            }),
            vm,
            ctx,
        };
        ls.write_all(b"ping").unwrap();
        ls.flush().unwrap();
        let mut sb = [0u8; 16];
        let n = server_read(&server, &mut sb);
        assert_eq!(&sb[..n], b"W:ping");
        server_write(&server, b"pong");
        let mut rb = [0u8; 32];
        let n = ls.read(&mut rb).unwrap();
        assert_eq!(&rb[..n], b"R:pong");
    }

    /// SUPPORT mask bits 2|4 bypass the data callbacks entirely — the engine
    /// re-checks `on_flags` on every read/write, so the callbacks must not run.
    #[test]
    fn direct_flags_bypass_callbacks() {
        let _g = SCRIPT_LOCK.lock().unwrap();
        let vm = test_vm(
            r#"
            function wa_lua_on_flags_cb() return 6 end
            function wa_lua_on_write_cb() error("write cb must not run") end
            function wa_lua_on_read_cb() error("read cb must not run") end
            "#,
        );
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let client = TcpStream::connect(("127.0.0.1", port)).unwrap();
        let (server, _) = listener.accept().unwrap();
        let mut ls = LuaStream {
            inner: Mutex::new(Inner {
                s: Box::new(TcpStreamBox(client)),
                out: std::collections::VecDeque::new(),
                fin: false,
            }),
            vm,
            ctx: ctx(),
        };
        ls.write_all(b"raw").unwrap();
        ls.flush().unwrap();
        let mut sb = [0u8; 16];
        let n = server_read(&server, &mut sb);
        assert_eq!(&sb[..n], b"raw");
        server_write(&server, b"back");
        let mut rb = [0u8; 16];
        let n = ls.read(&mut rb).unwrap();
        assert_eq!(&rb[..n], b"back");
    }

    /// RESULT.CLOSE (2): transformed data is delivered, then the stream ends —
    /// the relay's `state & 2` close path, not an error.
    #[test]
    fn read_close_delivers_then_eof() {
        let _g = SCRIPT_LOCK.lock().unwrap();
        let vm = test_vm(r#"function wa_lua_on_read_cb(ctx, d) return 2, d .. "!" end"#);
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let client = TcpStream::connect(("127.0.0.1", port)).unwrap();
        let (server, _) = listener.accept().unwrap();
        let mut ls = LuaStream {
            inner: Mutex::new(Inner {
                s: Box::new(TcpStreamBox(client)),
                out: std::collections::VecDeque::new(),
                fin: false,
            }),
            vm,
            ctx: ctx(),
        };
        server_write(&server, b"hi");
        let mut rb = [0u8; 16];
        let n = ls.read(&mut rb).unwrap();
        assert_eq!(&rb[..n], b"hi!");
        // State 2 closed the socket: subsequent reads return EOF.
        assert_eq!(ls.read(&mut rb).unwrap(), 0);
    }

    /// RESULT.DIRECT (4): this chunk is transformed; the flag latches and later
    /// reads skip the callback entirely.
    #[test]
    fn read_direct_latches_passthrough() {
        let _g = SCRIPT_LOCK.lock().unwrap();
        let vm = test_vm(
            r#"
            seen = 0
            function wa_lua_on_read_cb(ctx, d)
                seen = seen + 1
                return 4, "T:" .. d
            end
            "#,
        );
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let port = listener.local_addr().unwrap().port();
        let client = TcpStream::connect(("127.0.0.1", port)).unwrap();
        let (server, _) = listener.accept().unwrap();
        let mut ls = LuaStream {
            inner: Mutex::new(Inner {
                s: Box::new(TcpStreamBox(client)),
                out: std::collections::VecDeque::new(),
                fin: false,
            }),
            vm: vm.clone(),
            ctx: ctx(),
        };
        server_write(&server, b"a");
        let mut rb = [0u8; 16];
        let n = ls.read(&mut rb).unwrap();
        assert_eq!(&rb[..n], b"T:a");
        server_write(&server, b"b");
        let n = ls.read(&mut rb).unwrap();
        assert_eq!(&rb[..n], b"b"); // direct read: no transform
        let seen: i64 = vm.lock().unwrap().globals().get("seen").unwrap();
        assert_eq!(seen, 1, "callback ran once before the flag latched");
    }

    /// `resolve_lua_file` + `make_vm`: `<stem>.lua` and verbatim paths both
    /// resolve, globals/settings are visible to the script.
    #[test]
    fn script_loads_from_file() {
        let _g = SCRIPT_LOCK.lock().unwrap();
        let dir = std::env::temp_dir().join(format!("scw-lua-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let f = dir.join("marker_script.lua");
        std::fs::write(
            &f,
            "loaded_marker = settings.method\nfunction wa_lua_on_flags_cb() return 7 end",
        )
        .unwrap();
        let mut s = Server {
            path: f.to_string_lossy().into_owned(),
            method: "aes-256-cfb".into(),
            ..Server::default()
        };
        let vm = vm_for(&s).unwrap();
        {
            let lua = vm.lock().unwrap();
            let marker: String = lua.globals().get("loaded_marker").unwrap();
            assert_eq!(marker, "aes-256-cfb");
            assert_eq!(lua_on_flags(&lua, &ctx()), 7);
        }
        // The `<stem>.lua` rule: path without extension resolves to the file.
        s.path = f.with_extension("").to_string_lossy().into_owned();
        let vm2 = vm_for(&s).unwrap();
        let lua2 = vm2.lock().unwrap();
        assert_eq!(lua_on_flags(&lua2, &ctx()), 7);
        std::fs::remove_dir_all(&dir).ok();
    }

    /// CFB must be block-granular (EVP CFB128), not CFB8 — NIST vector.
    #[test]
    fn crypto_aes_cfb_block_feedback() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        // F.3.13 CFB128-AES128: pt 6bc1bee22e409f96e93d7e117393172a
        //                      ct 3b3fd92eb72dad20333449f8e83cfb4a
        vm.load(
            r#"
            local function unhex(s) return (s:gsub('..', function(c) return string.char(tonumber(c, 16)) end)) end
            local key = unhex("2b7e151628aed2a6abf7158809cf4f3c")
            local iv = unhex("000102030405060708090a0b0c0d0e0f")
            local pt = unhex("6bc1bee22e409f96e93d7e117393172a")
            local c = crypto.encrypt.new("aes-128-cfb", key, iv)
            ct = c:update(pt) .. c:final()
            "#,
        )
        .exec()
        .unwrap();
        let ct = vm.globals().get::<mlua::LuaString>("ct").unwrap();
        assert_eq!(
            ct.as_bytes().as_ref(),
            &[
                0x3b, 0x3f, 0xd9, 0x2e, 0xb7, 0x2d, 0xad, 0x20, 0x33, 0x34, 0x49, 0xf8, 0xe8, 0x3c,
                0xfb, 0x4a
            ]
        );
    }

    /// Raw flag returns binary bytes instead of lowercase hex.
    #[test]
    fn crypto_digest_raw_output() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        vm.load(
            r#"
            raw_out = crypto.digest("sha256", "abc", true)
            hex_out = crypto.digest("sha256", "abc")
            "#,
        )
        .exec()
        .unwrap();
        let raw = vm.globals().get::<mlua::LuaString>("raw_out").unwrap();
        assert_eq!(raw.as_bytes().len(), 32);
        assert_eq!(raw.as_bytes()[0], 0xba);
        let hex = vm.globals().get::<mlua::LuaString>("hex_out").unwrap();
        assert_eq!(
            hex.as_bytes().as_ref(),
            b"ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"
        );
    }

    fn server_read(s: &TcpStream, b: &mut [u8]) -> usize {
        let mut s = s;
        s.read(b).unwrap()
    }
    fn server_write(s: &TcpStream, b: &[u8]) {
        let mut s = s;
        s.write_all(b).unwrap();
        s.flush().unwrap();
    }
}
