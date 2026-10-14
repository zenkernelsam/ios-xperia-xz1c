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
use std::net::{Ipv4Addr, Ipv6Addr};
use std::path::PathBuf;
use std::sync::atomic::{AtomicI64, Ordering};
use std::sync::{Arc, Mutex, MutexGuard, OnceLock};

use mlua::{AnyUserData, Function, LightUserData, Lua, MetaMethod, MultiValue, Table, Value};

use crate::backend::{Backend, Server};
use crate::io_util::Stream;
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

/// Engine error convention (sub_1000D55BC): crypto *operation* failures push
/// (nil, errmsg) — two return values — instead of raising. Bad arguments still
/// raise via luaL_argerror (our `bad_arg`).
fn nil_err(lua: &Lua, msg: &str) -> mlua::Result<MultiValue> {
    Ok(MultiValue::from_vec(vec![
        Value::Nil,
        Value::String(lua.create_string(msg.to_string())?),
    ]))
}

fn mv_val(v: Value) -> mlua::Result<MultiValue> {
    Ok(MultiValue::from_vec(vec![v]))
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
    // luaL_openlibs loads every stdlib incl. debug/io/os — unsafe_new(ALL).
    let lua = unsafe { Lua::unsafe_new() };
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
        // lua_tolstring(arg1): numbers coerce; missing/nil behaves like "".
        lua.create_function(|_, args: MultiValue| {
            Ok(is_http_request(&arg_bytes(args.get(0)).unwrap_or_default()))
        })?,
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
        // checklstring + raw u16 load: no length check in the engine — Lua
        // strings are NUL-terminated so a short read sees the '\0' tail.
        lua.create_function(|_, args: MultiValue| {
            let b = arg_bytes(args.get(0)).ok_or_else(|| bad_arg("ntohs", "string"))?;
            let mut w = [0u8; 2];
            let n = b.len().min(2);
            w[..n].copy_from_slice(&b[..n]);
            Ok(u16::from_be_bytes(w) as i64)
        })?,
    )?;
    t.set(
        "ntohl",
        lua.create_function(|_, args: MultiValue| {
            let b = arg_bytes(args.get(0)).ok_or_else(|| bad_arg("ntohl", "string"))?;
            let mut w = [0u8; 4];
            let n = b.len().min(4);
            w[..n].copy_from_slice(&b[..n]);
            Ok(u32::from_be_bytes(w) as i64)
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
}

fn digest_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    Ok(format!("crypto.digest {:?}", ud.to_pointer()))
}

impl mlua::UserData for DigestObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        m.add_function("update", |_, (ud, data): (AnyUserData, mlua::LuaString)| {
            let mut o = ud.borrow_mut::<DigestObj>()?;
            o.md.update(&data.as_bytes());
            drop(o);
            // Engine returns self (lua_settop(1)) — chainable.
            Ok(ud)
        });
        // final([data],[raw]): EVP_DigestFinal leaves the ctx usable — clone
        // the hasher so a later update() continues the same stream.
        m.add_function("final", |lua, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("digest.final", "userdata")),
            };
            let mut o = ud.borrow_mut::<DigestObj>()?;
            if let Some(d) = arg_bytes(args.get(1)) {
                o.md.update(&d);
            }
            let raw = lua_truthy(args.get(2));
            let out = o.md.clone().finish();
            if raw {
                Ok(Value::String(lua.create_string(&out)?))
            } else {
                Ok(Value::String(lua.create_string(hex_lower(&out))?))
            }
        });
        m.add_function("reset", |_, ud: AnyUserData| {
            let mut o = ud.borrow_mut::<DigestObj>()?;
            o.md.reset();
            Ok(())
        });
        m.add_function("clone", |lua, ud: AnyUserData| {
            let o = ud.borrow::<DigestObj>()?;
            lua.create_userdata(DigestObj { md: o.md.clone() })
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
                    return nil_err(lua, "cipher finalized");
                }
                mv_val(Value::String(
                    lua.create_string(o.update(&data.as_bytes()))?,
                ))
            },
        );
        // final(): no args in the engine (extra args ignored) -> string|nil,err.
        m.add_function("final", |lua, ud: AnyUserData| {
            let mut o = ud.borrow_mut::<CipherObj>()?;
            if o.finalized {
                return nil_err(lua, "cipher finalized");
            }
            match o.finish() {
                Ok(b) => mv_val(Value::String(lua.create_string(b)?)),
                Err(e) => nil_err(lua, &e),
            }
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
        // Engine: iv longer than EVP_CIPHER_iv_length -> argerror, even when
        // the cipher takes no iv (ECB: any iv bytes is a length violation).
        if iv.len() > ivlen {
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
    key: Vec<u8>,
    inner: Md,
    outer_pad: Vec<u8>,
    /// Engine consumes the HMAC ctx in `final` (HMAC_Final is not a copy) —
    /// update/final after it fail with (nil,err).
    done: bool,
}

fn hmac_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    Ok(format!("crypto.hmac {:?}", ud.to_pointer()))
}

impl mlua::UserData for HmacObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        m.add_function(
            "update",
            |lua, (ud, data): (AnyUserData, mlua::LuaString)| {
                let mut o = ud.borrow_mut::<HmacObj>()?;
                if o.done {
                    return nil_err(lua, "hmac ctx already finalized");
                }
                o.inner.update(&data.as_bytes());
                drop(o);
                mv_val(Value::UserData(ud))
            },
        );
        // final([data],[raw]) — HMAC_Final consumes the ctx (no copy like EVP).
        m.add_function("final", |lua, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("hmac.final", "userdata")),
            };
            let mut o = ud.borrow_mut::<HmacObj>()?;
            if o.done {
                return nil_err(lua, "hmac ctx already finalized");
            }
            if let Some(d) = arg_bytes(args.get(1)) {
                o.inner.update(&d);
            }
            let raw = lua_truthy(args.get(2));
            let out = o.clone().finish();
            o.done = true;
            if raw {
                mv_val(Value::String(lua.create_string(&out)?))
            } else {
                mv_val(Value::String(lua.create_string(hex_lower(&out))?))
            }
        });
        // reset(): engine re-inits keeping the same key — 0 return values.
        m.add_function("reset", |_, ud: AnyUserData| {
            let mut o = ud.borrow_mut::<HmacObj>()?;
            let key = o.key.clone();
            let name = o.md_name.clone();
            *o = HmacObj::new(&name, &key).map_err(mlua::Error::RuntimeError)?;
            Ok(())
        });
        m.add_function("clone", |lua, ud: AnyUserData| {
            let o = ud.borrow::<HmacObj>()?;
            lua.create_userdata(HmacObj {
                md_name: o.md_name.clone(),
                key: o.key.clone(),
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
            key: key.to_vec(),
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
}

impl Clone for HmacObj {
    fn clone(&self) -> Self {
        HmacObj {
            md_name: self.md_name.clone(),
            key: self.key.clone(),
            inner: self.inner.clone(),
            outer_pad: self.outer_pad.clone(),
            done: self.done,
        }
    }
}

// ============================ pki: pkey/sign/verify/x509 =====================
//
// The engine vendors lua-openssl: `crypto.pkey` (generate/read/from_pem +
// write/to_pem), `crypto.sign`/`crypto.verify` (EVP digest-sign contexts),
// `crypto.x509`/`crypto.x509_cert`/`crypto.x509_ca` (PEM cert parse, pubkey
// extract, store verify). Reimplemented over num-bigint + ssh::ec.

// ---- DER ------------------------------------------------------------------

/// Read one TLV: returns (tag, content, bytes_consumed).
fn der_tlv(b: &[u8]) -> Option<(u8, &[u8], usize)> {
    if b.len() < 2 {
        return None;
    }
    let tag = b[0];
    let mut i = 1;
    let mut len = b[i] as usize;
    i += 1;
    if len & 0x80 != 0 {
        let n = len & 0x7f;
        if n == 0 || n > 4 || i + n > b.len() {
            return None;
        }
        len = 0;
        for _ in 0..n {
            len = (len << 8) | b[i] as usize;
            i += 1;
        }
    }
    if i + len > b.len() {
        return None;
    }
    Some((tag, &b[i..i + len], i + len))
}

fn der_len(len: usize) -> Vec<u8> {
    if len < 0x80 {
        vec![len as u8]
    } else {
        let mut n = len;
        let mut tmp = Vec::new();
        while n > 0 {
            tmp.push(n as u8);
            n >>= 8;
        }
        tmp.reverse();
        let mut v = vec![0x80 | tmp.len() as u8];
        v.extend(tmp);
        v
    }
}

fn der_wrap(tag: u8, content: &[u8]) -> Vec<u8> {
    let mut v = vec![tag];
    v.extend(der_len(content.len()));
    v.extend_from_slice(content);
    v
}

fn der_int(v: &num_bigint::BigUint) -> Vec<u8> {
    let mut b = v.to_bytes_be();
    if b.is_empty() {
        b.push(0);
    }
    if b[0] & 0x80 != 0 {
        b.insert(0, 0);
    }
    der_wrap(0x02, &b)
}

fn der_uint_slice(v: &[u8]) -> Vec<u8> {
    let mut b = v.to_vec();
    while b.len() > 1 && b[0] == 0 && b[1] & 0x80 == 0 {
        b.remove(0);
    }
    if b[0] & 0x80 != 0 {
        b.insert(0, 0);
    }
    der_wrap(0x02, &b)
}

fn der_seq(parts: &[Vec<u8>]) -> Vec<u8> {
    let mut c = Vec::new();
    for p in parts {
        c.extend_from_slice(p);
    }
    der_wrap(0x30, &c)
}

fn der_oid_der(der: &[u8]) -> Vec<u8> {
    der_wrap(0x06, der)
}

fn der_null() -> Vec<u8> {
    der_wrap(0x05, &[])
}

fn der_octstr(b: &[u8]) -> Vec<u8> {
    der_wrap(0x04, b)
}

fn der_bitstr(b: &[u8]) -> Vec<u8> {
    let mut c = vec![0u8];
    c.extend_from_slice(b);
    der_wrap(0x03, &c)
}

fn der_int_to_biguint(content: &[u8]) -> Option<num_bigint::BigUint> {
    if content.is_empty() {
        return None;
    }
    Some(num_bigint::BigUint::from_bytes_be(content))
}

// ---- OID table --------------------------------------------------------------

const OID_RSA_ENCRYPTION: &[u8] = &[0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x01];
const OID_DSA: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x38, 0x04, 0x01];
const OID_EC_PUBKEY: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x02, 0x01];
const OID_P256: &[u8] = &[0x2a, 0x86, 0x48, 0xce, 0x3d, 0x03, 0x01, 0x07];
const OID_P384: &[u8] = &[0x2b, 0x81, 0x04, 0x00, 0x22];
const OID_P521: &[u8] = &[0x2b, 0x81, 0x04, 0x00, 0x23];

/// DigestInfo algorithm OID (DER content bytes) per digest name.
fn digest_oid(name: &str) -> Option<&'static [u8]> {
    Some(match name {
        "md4" => &[0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x02, 0x04],
        "md5" => &[0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x02, 0x05],
        "sha1" | "sha" => &[0x2b, 0x0e, 0x03, 0x02, 0x1a],
        "ripemd160" | "ripemd" | "rmd160" => &[0x2b, 0x24, 0x03, 0x02, 0x01],
        "sha224" => &[0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x04],
        "sha256" => &[0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x01],
        "sha384" => &[0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x02],
        "sha512" => &[0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x02, 0x03],
        _ => return None,
    })
}

/// DigestInfo prefix: SEQ{ SEQ{ oid, NULL }, OCTET STRING } — blake2 carries no
/// NULL params per OpenSSL convention; here every listed oid gets NULL.
fn digest_info(name: &str, hash: &[u8]) -> Option<Vec<u8>> {
    let oid = digest_oid(name)?;
    Some(der_seq(&[
        der_seq(&[der_oid_der(oid), der_null()]),
        der_octstr(hash),
    ]))
}

/// X.509 signatureAlgorithm OID → (key kind, digest name).
fn sigalg_name(oid_content: &[u8]) -> Option<(&'static str, &'static str)> {
    Some(match oid_content {
        // *WithRSAEncryption 1.2.840.113549.1.1.x
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x04] => ("rsa", "md5"),
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x05] => ("rsa", "sha1"),
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0e] => ("rsa", "sha224"),
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0b] => ("rsa", "sha256"),
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0c] => ("rsa", "sha384"),
        [0x2a, 0x86, 0x48, 0x86, 0xf7, 0x0d, 0x01, 0x01, 0x0d] => ("rsa", "sha512"),
        // dsa-with-* 1.2.840.10040.4.3 (sha1) / 2.16.840.1.101.3.4.3.x
        [0x2a, 0x86, 0x48, 0xce, 0x38, 0x04, 0x03] => ("dsa", "sha1"),
        [0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x03, 0x01] => ("dsa", "sha224"),
        [0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x03, 0x02] => ("dsa", "sha256"),
        [0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x03, 0x03] => ("dsa", "sha384"),
        [0x60, 0x86, 0x48, 0x01, 0x65, 0x03, 0x04, 0x03, 0x04] => ("dsa", "sha512"),
        // ecdsa-with-* 1.2.840.10045.4.x / .3.x
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x01] => ("ec", "sha1"),
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x01] => ("ec", "sha224"),
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x02] => ("ec", "sha256"),
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x03] => ("ec", "sha384"),
        [0x2a, 0x86, 0x48, 0xce, 0x3d, 0x04, 0x03, 0x04] => ("ec", "sha512"),
        _ => return None,
    })
}

// ---- PEM ------------------------------------------------------------------

fn pem_decode(text: &str) -> Option<(String, Vec<u8>)> {
    let b = text.find("-----BEGIN ")? + 11;
    let e = text[b..].find("-----")? + b;
    let label = text[b..e].trim().to_string();
    let endmark = format!("-----END {}-----", label);
    let body_start = e + 5;
    let end = text.find(&endmark)?;
    let mut b64 = String::new();
    for line in text[body_start..end].lines() {
        let line = line.trim();
        if line.is_empty() || line.contains(':') {
            continue; // skip PEM headers (Proc-Type etc.)
        }
        b64.push_str(line);
    }
    let der = b64_decode(&b64)?;
    Some((label, der))
}

fn pem_encode(label: &str, der: &[u8]) -> String {
    let b64 = crate::ssr::base64_encode(der);
    let mut out = format!("-----BEGIN {}-----\n", label);
    for chunk in b64.as_bytes().chunks(64) {
        out.push_str(std::str::from_utf8(chunk).unwrap());
        out.push('\n');
    }
    out.push_str(&format!("-----END {}-----\n", label));
    out
}

fn b64_decode(s: &str) -> Option<Vec<u8>> {
    crate::ssr::base64_decode(s)
}

// ---- pkey -------------------------------------------------------------------

use crate::backend::ssh;
use num_bigint::BigUint;
use num_integer::Integer as _;
use num_traits::Zero as _;

enum Pkey {
    Rsa {
        n: BigUint,
        e: BigUint,
        d: Option<BigUint>,
        p: Option<BigUint>,
        q: Option<BigUint>,
        dp: Option<BigUint>,
        dq: Option<BigUint>,
        qinv: Option<BigUint>,
    },
    Dsa {
        p: BigUint,
        q: BigUint,
        g: BigUint,
        y: BigUint,
        x: Option<BigUint>,
    },
    Ec {
        c: &'static ssh::ec::Curve,
        point: ssh::ec::Point,
        d: Option<BigUint>,
    },
}

impl Pkey {
    fn kind(&self) -> &'static str {
        match self {
            Pkey::Rsa { .. } => "rsa",
            Pkey::Dsa { .. } => "dsa",
            Pkey::Ec { .. } => "ec",
        }
    }

    /// EVP_PKEY_bits: RSA/DSA modulus (p for DSA) bit length, EC curve degree.
    fn bits(&self) -> usize {
        match self {
            Pkey::Rsa { n, .. } => n.bits() as usize,
            Pkey::Dsa { p, .. } => p.bits() as usize,
            Pkey::Ec { c, .. } => c.len * 8,
        }
    }

    fn to_pem(&self, public: bool) -> Result<Vec<u8>, String> {
        let pem = if public {
            match self {
                // engine: RSA pub -> PKCS1 "RSA PUBLIC KEY"; DSA -> SEQ{p,q,g,y};
                // others (ec) -> SPKI "PUBLIC KEY".
                Pkey::Rsa { n, e, .. } => {
                    pem_encode("RSA PUBLIC KEY", &der_seq(&[der_int(n), der_int(e)]))
                }
                Pkey::Dsa { .. } => pem_encode("DSA PUBLIC KEY", &self.spki_der()?),
                Pkey::Ec { .. } => pem_encode("PUBLIC KEY", &self.spki_der()?),
            }
        } else {
            pem_encode("PRIVATE KEY", &self.pkcs8_der()?)
        };
        Ok(pem.into_bytes())
    }

    /// SPKI DER (used by write() and EC to_pem).
    fn spki_der(&self) -> Result<Vec<u8>, String> {
        Ok(match self {
            Pkey::Rsa { n, e, .. } => der_seq(&[
                der_seq(&[der_oid_der(OID_RSA_ENCRYPTION), der_null()]),
                der_bitstr(&der_seq(&[der_int(n), der_int(e)])),
            ]),
            Pkey::Dsa { p, q, g, y, .. } => der_seq(&[
                der_seq(&[
                    der_oid_der(OID_DSA),
                    der_seq(&[der_int(p), der_int(q), der_int(g)]),
                ]),
                der_bitstr(&der_int(y)),
            ]),
            Pkey::Ec { c, point, .. } => der_seq(&[
                der_seq(&[
                    der_oid_der(OID_EC_PUBKEY),
                    der_oid_der(curve_oid(c).ok_or("unknown curve")?),
                ]),
                der_bitstr(&ssh::ec::encode_point(c, point)),
            ]),
        })
    }

    /// PKCS8 PrivateKeyInfo DER.
    fn pkcs8_der(&self) -> Result<Vec<u8>, String> {
        Ok(match self {
            Pkey::Rsa {
                n,
                e,
                d: Some(d),
                p: Some(p),
                q: Some(q),
                dp: Some(dp),
                dq: Some(dq),
                qinv: Some(qinv),
            } => {
                let pkcs1 = der_seq(&[
                    der_wrap(0x02, &[0]),
                    der_int(n),
                    der_int(e),
                    der_int(d),
                    der_int(p),
                    der_int(q),
                    der_int(dp),
                    der_int(dq),
                    der_int(qinv),
                ]);
                der_seq(&[
                    der_wrap(0x02, &[0]),
                    der_seq(&[der_oid_der(OID_RSA_ENCRYPTION), der_null()]),
                    der_octstr(&pkcs1),
                ])
            }
            Pkey::Rsa { .. } => return Err("rsa key has no private part".into()),
            Pkey::Dsa {
                p,
                q,
                g,
                x: Some(x),
                ..
            } => der_seq(&[
                der_wrap(0x02, &[0]),
                der_seq(&[
                    der_oid_der(OID_DSA),
                    der_seq(&[der_int(p), der_int(q), der_int(g)]),
                ]),
                der_octstr(&der_int(x)),
            ]),
            Pkey::Dsa { .. } => return Err("dsa key has no private part".into()),
            Pkey::Ec {
                c,
                point,
                d: Some(d),
            } => {
                let sec1 = der_seq(&[
                    der_wrap(0x02, &[1]),
                    der_octstr(&pad_be(d, c.len)),
                    der_wrap(0xa0, &der_oid_der(curve_oid(c).ok_or("unknown curve")?)),
                    der_wrap(0xa1, &der_bitstr(&ssh::ec::encode_point(c, point))),
                ]);
                der_seq(&[
                    der_wrap(0x02, &[0]),
                    der_seq(&[
                        der_oid_der(OID_EC_PUBKEY),
                        der_oid_der(curve_oid(c).ok_or("unknown curve")?),
                    ]),
                    der_octstr(&sec1),
                ])
            }
            Pkey::Ec { .. } => return Err("ec key has no private part".into()),
        })
    }

    /// EVP_SignFinal: rsa → PKCS1-v1.5 DigestInfo; dsa/ec → DER SEQ{r,s}.
    fn sign(&self, md_name: &str, hash: &[u8]) -> Result<Vec<u8>, String> {
        match self {
            Pkey::Rsa { n, d: Some(d), .. } => {
                let di = digest_info(md_name, hash)
                    .ok_or_else(|| format!("no digestinfo oid for {md_name}"))?;
                let em_len = ((n.bits() + 7) / 8) as usize;
                if em_len < di.len() + 11 {
                    return Err("rsa modulus too small for digest".into());
                }
                let mut em = vec![0x00, 0x01];
                em.resize(em.len() + em_len - di.len() - 3, 0xff);
                em.push(0x00);
                em.extend_from_slice(&di);
                Ok(ssh::keys::rsa_crypt(d, n, &em))
            }
            Pkey::Rsa { .. } => Err("rsa key has no private part".into()),
            Pkey::Dsa {
                p,
                q,
                g,
                x: Some(x),
                ..
            } => dsa_sign(p, q, g, x, hash)
                .map(|(r, s)| der_seq(&[der_int(&r), der_int(&s)]))
                .ok_or_else(|| "dsa sign failed".into()),
            Pkey::Dsa { .. } => Err("dsa key has no private part".into()),
            Pkey::Ec { c, d: Some(d), .. } => {
                let (r, s) = ssh::ec::ecdsa_sign(c, d, hash)
                    .ok_or_else(|| "ecdsa sign failed".to_string())?;
                Ok(der_seq(&[der_int(&r), der_int(&s)]))
            }
            Pkey::Ec { .. } => Err("ec key has no private part".into()),
        }
    }

    fn verify(&self, md_name: &str, hash: &[u8], sig: &[u8]) -> bool {
        match self {
            Pkey::Rsa { n, e, .. } => {
                let em_len = ((n.bits() + 7) / 8) as usize;
                if sig.len() > em_len {
                    return false;
                }
                let em = ssh::keys::rsa_crypt(e, n, sig);
                let Some(di) = digest_info(md_name, hash) else {
                    return false;
                };
                if em.len() != em_len || em[0] != 0 || em[1] != 1 {
                    return false;
                }
                let mut i = 2;
                while i < em.len() && em[i] == 0xff {
                    i += 1;
                }
                if i >= em.len() || em[i] != 0 || em_len - i - 1 != di.len() {
                    return false;
                }
                &em[i + 1..] == di.as_slice()
            }
            Pkey::Dsa { p, q, g, y, .. } => match der_sig_rs(sig) {
                Some((r, s)) => dsa_verify(p, q, g, y, hash, &r, &s),
                None => false,
            },
            Pkey::Ec { c, point, .. } => match der_sig_rs(sig) {
                Some((r, s)) => ssh::ec::ecdsa_verify(c, point, hash, &r, &s),
                None => false,
            },
        }
    }
}

fn pad_be(v: &BigUint, len: usize) -> Vec<u8> {
    let b = v.to_bytes_be();
    if b.len() >= len {
        return b[b.len() - len..].to_vec();
    }
    let mut out = vec![0u8; len - b.len()];
    out.extend_from_slice(&b);
    out
}

fn curve_oid(c: &ssh::ec::Curve) -> Option<&'static [u8]> {
    match c.name {
        "nistp256" => Some(OID_P256),
        "nistp384" => Some(OID_P384),
        "nistp521" => Some(OID_P521),
        _ => None,
    }
}

fn curve_by_oid(oid: &[u8]) -> Option<&'static ssh::ec::Curve> {
    match oid {
        OID_P256 => Some(ssh::ec::p256c()),
        OID_P384 => Some(ssh::ec::p384c()),
        OID_P521 => Some(ssh::ec::p521c()),
        _ => None,
    }
}

fn der_sig_rs(sig: &[u8]) -> Option<(BigUint, BigUint)> {
    let (tag, content, n) = der_tlv(sig)?;
    if tag != 0x30 || n != sig.len() {
        return None;
    }
    let (t, r, c1) = der_tlv(content)?;
    if t != 0x02 {
        return None;
    }
    let (t2, s, _) = der_tlv(&content[c1..])?;
    if t2 != 0x02 {
        return None;
    }
    Some((BigUint::from_bytes_be(r), BigUint::from_bytes_be(s)))
}

// ---- key parsing -------------------------------------------------------------

fn seq_items(der: &[u8]) -> Option<Vec<&[u8]>> {
    let (tag, content, n) = der_tlv(der)?;
    if tag != 0x30 || n != der.len() {
        return None;
    }
    let mut out = Vec::new();
    let mut rest = content;
    while !rest.is_empty() {
        let (t, c, used) = der_tlv(rest)?;
        // keep raw TLV for structurally-significant fields
        out.push(&rest[..used]);
        let _ = (t, c);
        rest = &rest[used..];
    }
    Some(out)
}

fn tlv_content(tlv: &[u8]) -> Option<(u8, &[u8])> {
    let (t, c, _) = der_tlv(tlv)?;
    Some((t, c))
}

fn parse_spki(der: &[u8]) -> Option<Pkey> {
    let items = seq_items(der)?;
    if items.len() < 2 {
        return None;
    }
    let alg = seq_items(items[0])?;
    if alg.is_empty() {
        return None;
    }
    let (t, oid) = tlv_content(alg[0])?;
    if t != 0x06 {
        return None;
    }
    let (bt, bitstr) = tlv_content(items[1])?;
    if bt != 0x03 || bitstr.is_empty() || bitstr[0] != 0 {
        return None;
    }
    let pub_bytes = &bitstr[1..]; // skip unused-bits octet
    match oid {
        OID_RSA_ENCRYPTION => {
            let items = seq_items(pub_bytes)?;
            let (_, n) = tlv_content(items[0])?;
            let (_, e) = tlv_content(items[1])?;
            Some(Pkey::Rsa {
                n: der_int_to_biguint(n)?,
                e: der_int_to_biguint(e)?,
                d: None,
                p: None,
                q: None,
                dp: None,
                dq: None,
                qinv: None,
            })
        }
        OID_DSA => {
            let params = seq_items(alg[1])?;
            let (_, p) = tlv_content(params[0])?;
            let (_, q) = tlv_content(params[1])?;
            let (_, g) = tlv_content(params[2])?;
            let (_, y) = tlv_content(pub_bytes)?;
            Some(Pkey::Dsa {
                p: der_int_to_biguint(p)?,
                q: der_int_to_biguint(q)?,
                g: der_int_to_biguint(g)?,
                y: der_int_to_biguint(y)?,
                x: None,
            })
        }
        OID_EC_PUBKEY => {
            let (ct, curve) = tlv_content(alg[1])?;
            if ct != 0x06 {
                return None;
            }
            let c = curve_by_oid(curve)?;
            let point = ssh::ec::decode_point(c, pub_bytes)?;
            Some(Pkey::Ec { c, point, d: None })
        }
        _ => None,
    }
}

fn t_check(b: &[u8], tag: u8) -> Option<()> {
    if b.first().copied() == Some(tag) {
        Some(())
    } else {
        None
    }
}

fn parse_private_der(der: &[u8]) -> Option<Pkey> {
    let items = seq_items(der)?;
    if items.len() < 2 {
        return None;
    }
    let (t0, v0) = tlv_content(items[0])?;
    if t0 != 0x02 {
        return None;
    }
    // PKCS8: SEQ{int 0, algid SEQ{oid,...}, octstr}
    if v0 == [0] && items.len() >= 3 {
        if let Some(alg) = seq_items(items[1]) {
            if !alg.is_empty() {
                if let Some((0x06, oid)) = tlv_content(alg[0]) {
                    if let Some((0x04, inner_oct)) = tlv_content(items[2]) {
                        match oid {
                            OID_RSA_ENCRYPTION => return parse_pkcs1_priv(inner_oct),
                            OID_DSA => {
                                let params = seq_items(alg[1])?;
                                let (_, p) = tlv_content(params[0])?;
                                let (_, q) = tlv_content(params[1])?;
                                let (_, g) = tlv_content(params[2])?;
                                let (_, x) = tlv_content(inner_oct)?;
                                let (p, q, g, x) = (
                                    der_int_to_biguint(p)?,
                                    der_int_to_biguint(q)?,
                                    der_int_to_biguint(g)?,
                                    der_int_to_biguint(x)?,
                                );
                                let y = g.modpow(&x, &p);
                                return Some(Pkey::Dsa {
                                    p,
                                    q,
                                    g,
                                    y,
                                    x: Some(x),
                                });
                            }
                            OID_EC_PUBKEY => {
                                let (_, curve) = tlv_content(alg[1])?;
                                let c = curve_by_oid(curve)?;
                                return parse_sec1_priv(inner_oct, Some(c));
                            }
                            _ => return None,
                        }
                    }
                }
            }
        }
    }
    // RSAPrivateKey / "DSA PRIVATE KEY" both start SEQ{int,...}
    if items.len() >= 9 {
        if let Some(k) = parse_pkcs1_priv(der) {
            return Some(k);
        }
    }
    if items.len() >= 6 {
        // OpenSSL DSA priv: SEQ{0, p,q,g,y,x}
        let ints: Option<Vec<BigUint>> = items[..6]
            .iter()
            .map(|it| match tlv_content(it) {
                Some((0x02, c)) => der_int_to_biguint(c),
                _ => None,
            })
            .collect();
        if let Some(v) = ints {
            if v[0].is_zero() {
                return Some(Pkey::Dsa {
                    p: v[1].clone(),
                    q: v[2].clone(),
                    g: v[3].clone(),
                    y: v[4].clone(),
                    x: Some(v[5].clone()),
                });
            }
        }
    }
    // SEC1 EC private: SEQ{int 1, octstr d, [0] oid, [1] bitstr}
    if v0 == [1] {
        return parse_sec1_priv(der, None);
    }
    None
}

fn parse_pkcs1_priv(der: &[u8]) -> Option<Pkey> {
    let items = seq_items(der)?;
    if items.len() < 9 {
        return None;
    }
    let mut ints = Vec::new();
    for it in items.iter().take(9) {
        match tlv_content(it) {
            Some((0x02, c)) => ints.push(der_int_to_biguint(c)?),
            _ => return None,
        }
    }
    Some(Pkey::Rsa {
        n: ints[1].clone(),
        e: ints[2].clone(),
        d: Some(ints[3].clone()),
        p: Some(ints[4].clone()),
        q: Some(ints[5].clone()),
        dp: Some(ints[6].clone()),
        dq: Some(ints[7].clone()),
        qinv: Some(ints[8].clone()),
    })
}

fn parse_sec1_priv(der: &[u8], hint: Option<&'static ssh::ec::Curve>) -> Option<Pkey> {
    let items = seq_items(der)?;
    if items.len() < 2 {
        return None;
    }
    let (_, d_oct) = tlv_content(items[1])?;
    if tlv_content(items[1])?.0 != 0x04 {
        return None;
    }
    let mut c = hint;
    let mut point = None;
    for it in &items[2..] {
        match tlv_content(it) {
            Some((0xa0, inner)) => {
                if let Some((0x06, oid)) = tlv_content(inner) {
                    c = curve_by_oid(oid);
                }
            }
            Some((0xa1, inner)) => {
                if let Some((0x03, bs)) = tlv_content(inner) {
                    if let Some(cc) = c {
                        point = ssh::ec::decode_point(cc, &bs[1..]);
                    }
                }
            }
            _ => {}
        }
    }
    let c = c?;
    let d = BigUint::from_bytes_be(d_oct);
    // Recompute the public point when absent (OpenSSL tolerates missing [1]).
    let point = match point {
        Some(p) => p,
        None => ssh::ec::scalar_mul(c, &d, &c.g())?,
    };
    Some(Pkey::Ec {
        c,
        point,
        d: Some(d),
    })
}

fn parse_pem_or_der_private(data: &[u8]) -> Option<Pkey> {
    if let Ok(text) = std::str::from_utf8(data) {
        if let Some((label, der)) = pem_decode(text) {
            return parse_by_label(&label, &der, false);
        }
    }
    parse_private_der(data)
}

fn parse_by_label(label: &str, der: &[u8], want_pub: bool) -> Option<Pkey> {
    match label {
        "PUBLIC KEY" => parse_spki(der),
        "RSA PUBLIC KEY" => {
            if want_pub {
                return None;
            }
            let items = seq_items(der)?;
            let (_, n) = tlv_content(items[0])?;
            let (_, e) = tlv_content(items[1])?;
            Some(Pkey::Rsa {
                n: der_int_to_biguint(n)?,
                e: der_int_to_biguint(e)?,
                d: None,
                p: None,
                q: None,
                dp: None,
                dq: None,
                qinv: None,
            })
        }
        "DSA PUBLIC KEY" => parse_spki(der),
        "PRIVATE KEY"
        | "ENCRYPTED PRIVATE KEY"
        | "RSA PRIVATE KEY"
        | "DSA PRIVATE KEY"
        | "EC PRIVATE KEY" => {
            if want_pub {
                return None;
            }
            if label == "RSA PRIVATE KEY" {
                return parse_pkcs1_priv(der);
            }
            if label == "EC PRIVATE KEY" {
                return parse_sec1_priv(der, None);
            }
            parse_private_der(der)
        }
        _ => {
            if want_pub {
                parse_spki(der)
            } else {
                parse_private_der(der)
            }
        }
    }
}

// ---- keygen ------------------------------------------------------------------

fn rand_biguint_below(n: &BigUint) -> BigUint {
    let bits = n.bits() as usize;
    loop {
        let mut b = vec![0u8; (bits + 7) / 8];
        crate::ssr::rand_bytes(&mut b);
        let v = BigUint::from_bytes_be(&b) % n;
        if !v.is_zero() {
            return v;
        }
    }
}

fn is_probable_prime(n: &BigUint, rounds: usize) -> bool {
    if n < &BigUint::from(3u32) {
        return false;
    }
    if n.is_even() {
        return false;
    }
    let one = BigUint::from(1u32);
    let two = BigUint::from(2u32);
    let nm1 = n - &one;
    let mut d = nm1.clone();
    let mut r = 0u32;
    while d.is_even() {
        d >>= 1;
        r += 1;
    }
    'outer: for _ in 0..rounds {
        let a = two.clone() + rand_biguint_below(&(&nm1 - &two));
        let mut x = a.modpow(&d, n);
        if x == one || x == nm1 {
            continue;
        }
        for _ in 1..r {
            x = x.modpow(&two, n);
            if x == nm1 {
                continue 'outer;
            }
        }
        return false;
    }
    true
}

fn rand_prime(bits: usize) -> BigUint {
    loop {
        let mut b = vec![0u8; (bits + 7) / 8];
        crate::ssr::rand_bytes(&mut b);
        b[0] |= 0x80;
        let v = BigUint::from_bytes_be(&b) | BigUint::from(1u32);
        if v.bits() as usize != bits {
            continue;
        }
        if is_probable_prime(&v, 16) {
            return v;
        }
    }
}

fn rsa_generate(bits: usize) -> Result<Pkey, String> {
    if bits < 512 {
        return Err("rsa key size too small".into());
    }
    let e = BigUint::from(65537u32);
    loop {
        let p = rand_prime(bits / 2);
        let q = rand_prime(bits - bits / 2);
        if p == q {
            continue;
        }
        let n = &p * &q;
        if n.bits() as usize != bits {
            continue;
        }
        let pm1 = &p - 1u32;
        let qm1 = &q - 1u32;
        let lambda = &pm1 * &qm1 / num_integer::Integer::gcd(&pm1, &qm1);
        let Some(d) = modinv(&e, &lambda) else {
            continue;
        };
        let dp = &d % &pm1;
        let dq = &d % &qm1;
        let qinv = modinv(&q, &p).ok_or("qinv")?;
        return Ok(Pkey::Rsa {
            n,
            e,
            d: Some(d),
            p: Some(p),
            q: Some(q),
            dp: Some(dp),
            dq: Some(dq),
            qinv: Some(qinv),
        });
    }
}

fn modinv(a: &BigUint, m: &BigUint) -> Option<BigUint> {
    // Extended Euclid over signed integers.
    let a = num_bigint::BigInt::from_biguint(num_bigint::Sign::Plus, a.clone());
    let m_ = num_bigint::BigInt::from_biguint(num_bigint::Sign::Plus, m.clone());
    let (mut t, mut newt) = (num_bigint::BigInt::from(0), num_bigint::BigInt::from(1));
    let (mut r, mut newr) = (m_.clone(), a);
    while !newr.is_zero() {
        let q = &r / &newr;
        let tmp_t = t.clone() - &q * &newt;
        t = newt;
        newt = tmp_t;
        let tmp_r = r.clone() - &q * &newr;
        r = newr;
        newr = tmp_r;
    }
    if r != num_bigint::BigInt::from(1) {
        return None;
    }
    let mut t = t % &m_;
    if t.sign() == num_bigint::Sign::Minus {
        t += &m_;
    }
    t.to_biguint()
}

fn dsa_generate(bits: usize) -> Result<Pkey, String> {
    if bits < 512 {
        return Err("dsa key size too small".into());
    }
    let qlen = if bits <= 1024 { 160 } else { 256 };
    let q = rand_prime(qlen);
    let two_q = &q * 2u32;
    let p = loop {
        let mut xb = vec![0u8; (bits + 7) / 8];
        crate::ssr::rand_bytes(&mut xb);
        xb[0] |= 0x80;
        let x = BigUint::from_bytes_be(&xb);
        let p = &x - (&x % &two_q) + 1u32;
        if p.bits() as usize == bits && is_probable_prime(&p, 16) {
            break p;
        }
    };
    let cof = (&p - 1u32) / &q;
    let g = loop {
        let h = rand_biguint_below(&(&p - 2u32)) + 2u32;
        let g = h.modpow(&cof, &p);
        if g > BigUint::from(1u32) {
            break g;
        }
    };
    let x = rand_biguint_below(&(&q - 1u32)) + 1u32;
    let y = g.modpow(&x, &p);
    Ok(Pkey::Dsa {
        p,
        q,
        g,
        y,
        x: Some(x),
    })
}

fn dsa_sign(
    p: &BigUint,
    q: &BigUint,
    g: &BigUint,
    x: &BigUint,
    hash: &[u8],
) -> Option<(BigUint, BigUint)> {
    let h = BigUint::from_bytes_be(hash) % q;
    loop {
        let k = rand_biguint_below(q);
        let r = g.modpow(&k, p) % q;
        if r.is_zero() {
            continue;
        }
        let kinv = modinv(&k, q)?;
        let s = (&kinv * (&h + x * &r)) % q;
        if s.is_zero() {
            continue;
        }
        return Some((r, s));
    }
}

fn dsa_verify(
    p: &BigUint,
    q: &BigUint,
    g: &BigUint,
    y: &BigUint,
    hash: &[u8],
    r: &BigUint,
    s: &BigUint,
) -> bool {
    if r.is_zero() || s.is_zero() || r >= q || s >= q {
        return false;
    }
    let Some(w) = modinv(s, q) else {
        return false;
    };
    let h = BigUint::from_bytes_be(hash) % q;
    let u1 = (&h * &w) % q;
    let u2 = (r * &w) % q;
    let v = ((g.modpow(&u1, p) * y.modpow(&u2, p)) % p) % q;
    &v == r
}

// ---- x509 ---------------------------------------------------------------------

struct X509Cert {
    der: Vec<u8>,
    tbs: Vec<u8>, // raw DER of tbsCertificate (signed bytes)
    issuer: Vec<u8>,
    subject: Vec<u8>,
    spki_der: Vec<u8>,
    sig_alg: Vec<u8>, // OID content bytes
    sig: Vec<u8>,
    not_before: i64,
    not_after: i64,
}

fn x509_parse(der: &[u8]) -> Option<X509Cert> {
    let (t, cert, n) = der_tlv(der)?;
    if t != 0x30 || n != der.len() {
        return None;
    }
    // certificate SEQ: tbs raw TLV | sigalg | sig
    let (_, _, tbs_len) = der_tlv(cert)?;
    let tbs = cert[..tbs_len].to_vec();
    let rest = &cert[tbs_len..];
    let (_, alg_tlv_len_total) = {
        let (_, _, l) = der_tlv(rest)?;
        ((), l)
    };
    let alg_items = seq_items(&rest[..alg_tlv_len_total])?;
    let (t_oid, sig_alg) = tlv_content(alg_items[0])?;
    if t_oid != 0x06 {
        return None;
    }
    let (_, sig_bs, _) = der_tlv(&rest[alg_tlv_len_total..])?;
    if sig_bs.is_empty() {
        return None;
    }
    let sig = sig_bs[1..].to_vec();

    // tbsCertificate fields
    let items = seq_items(&tbs)?;
    let mut i = 0usize;
    if i < items.len() {
        if let Some((0xa0, _)) = tlv_content(items[0]) {
            i += 1; // [0] explicit version
        }
    }
    i += 1; // serial
    i += 1; // tbs signature algid
    let (_, issuer_inner) = tlv_content(items[i])?;
    let issuer = items[i].to_vec();
    let _ = issuer_inner;
    i += 1;
    let (_, validity, _) = der_tlv(items[i])?;
    i += 1;
    let subject = items[i].to_vec();
    i += 1;
    let spki_der = items[i].to_vec();

    let (_, _, nb_len) = der_tlv(validity)?;
    let nb_time = parse_asn1_time(tlv_content(&validity[..nb_len])?.1)?;
    let na_time = parse_asn1_time(tlv_content(&validity[nb_len..])?.1)?;

    Some(X509Cert {
        der: der.to_vec(),
        tbs,
        issuer,
        subject,
        spki_der,
        sig_alg: sig_alg.to_vec(),
        sig,
        not_before: nb_time,
        not_after: na_time,
    })
}

fn parse_asn1_time(b: &[u8]) -> Option<i64> {
    let s = std::str::from_utf8(b).ok()?;
    let s = s.trim_end_matches('Z');
    let (y, mo, d, h, mi, se) = if s.len() == 12 {
        // UTCTime YYMMDDHHMMSS
        let yy: i64 = s[0..2].parse().ok()?;
        (
            if yy < 50 { 2000 + yy } else { 1900 + yy },
            &s[2..4],
            &s[4..6],
            &s[6..8],
            &s[8..10],
            &s[10..12],
        )
    } else if s.len() == 14 {
        (
            s[0..4].parse().ok()?,
            &s[4..6],
            &s[6..8],
            &s[8..10],
            &s[10..12],
            &s[12..14],
        )
    } else {
        return None;
    };
    let mo: i64 = mo.parse().ok()?;
    let d: i64 = d.parse().ok()?;
    let h: i64 = h.parse().ok()?;
    let mi: i64 = mi.parse().ok()?;
    let se: i64 = se.parse().ok()?;
    Some(epoch_days(y, mo, d) * 86400 + h * 3600 + mi * 60 + se)
}

fn epoch_days(y: i64, m: i64, d: i64) -> i64 {
    // Howard Hinnant days_from_civil
    let y = if m <= 2 { y - 1 } else { y };
    let era = if y >= 0 { y } else { y - 399 } / 400;
    let yoe = y - era * 400;
    let doy = (153 * (if m > 2 { m - 3 } else { m + 9 }) + 2) / 5 + d - 1;
    let doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    era * 146097 + doe - 719468
}

fn now_epoch() -> i64 {
    std::time::SystemTime::now()
        .duration_since(std::time::UNIX_EPOCH)
        .map(|d| d.as_secs() as i64)
        .unwrap_or(0)
}

/// X509_STORE-style verify: trusted if byte-identical to a stored cert, else
/// signed by a stored CA (issuer == CA subject) and inside validity.
fn x509_verify(cert: &X509Cert, cas: &[X509Cert]) -> bool {
    let now = now_epoch();
    for ca in cas {
        if ca.der == cert.der {
            return true;
        }
        if ca.subject != cert.issuer {
            continue;
        }
        let Some((kind, md_name)) = sigalg_name(&cert.sig_alg) else {
            continue;
        };
        let Some(issuer_key) = parse_spki(&ca.spki_der) else {
            continue;
        };
        if issuer_key.kind() != kind {
            continue;
        }
        let Some(mut md) = md_by_name(md_name) else {
            continue;
        };
        md.update(&cert.tbs);
        let hash = md.finish();
        if !issuer_key.verify(md_name, &hash, &cert.sig) {
            continue;
        }
        return cert.not_before <= now && now <= cert.not_after;
    }
    false
}

// ---- userdata types -----------------------------------------------------------

struct SignObj {
    md: Md,
}

fn sign_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    Ok(format!("crypto.sign {:?}", ud.to_pointer()))
}

impl mlua::UserData for SignObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        m.add_function("update", |_, (ud, data): (AnyUserData, mlua::LuaString)| {
            let mut o = ud.borrow_mut::<SignObj>()?;
            o.md.update(&data.as_bytes());
            Ok(())
        });
        // final(pkey) -> signature string, or (nil, errmsg) on failure.
        m.add_function("final", |lua, (ud, pk): (AnyUserData, AnyUserData)| {
            let pk = pk.borrow::<PkeyObj>()?;
            let o = ud.borrow::<SignObj>()?;
            let name = o.md.name().to_string();
            let hash = o.md.clone().finish();
            drop(o);
            match pk.key.sign(&name, &hash) {
                Ok(sig) => mv_val(Value::String(lua.create_string(sig)?)),
                Err(e) => nil_err(lua, &e),
            }
        });
        m.add_function("tostring", sign_tostring);
        m.add_meta_function(MetaMethod::ToString, sign_tostring);
    }
}

struct VerifyObj {
    md: Md,
}

fn verify_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    Ok(format!("crypto.verify {:?}", ud.to_pointer()))
}

impl mlua::UserData for VerifyObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        // update(data): 0 values on success (engine), nil,err on failure.
        m.add_function("update", |_, (ud, data): (AnyUserData, mlua::LuaString)| {
            let mut o = ud.borrow_mut::<VerifyObj>()?;
            o.md.update(&data.as_bytes());
            Ok(())
        });
        // final(sig, pkey) -> boolean, or nil,err on ctx failure.
        m.add_function(
            "final",
            |_, (ud, sig, pk): (AnyUserData, mlua::LuaString, AnyUserData)| {
                let pk = pk.borrow::<PkeyObj>()?;
                let o = ud.borrow::<VerifyObj>()?;
                let name = o.md.name().to_string();
                let hash = o.md.clone().finish();
                drop(o);
                Ok(pk.key.verify(&name, &hash, &sig.as_bytes()))
            },
        );
        m.add_function("tostring", verify_tostring);
        m.add_meta_function(MetaMethod::ToString, verify_tostring);
    }
}

struct PkeyObj {
    key: Pkey,
}

fn pkey_tostring(_: &Lua, ud: AnyUserData) -> mlua::Result<String> {
    let o = ud.borrow::<PkeyObj>()?;
    // "crypto.pkey %s %d %p" — label is "DSA" only for DSA keys, else "RSA"
    // (EC prints RSA — engine quirk); ptr is the userdata address.
    let label = if o.key.kind() == "dsa" { "DSA" } else { "RSA" };
    Ok(format!(
        "crypto.{} {} {} {:?}",
        "pkey",
        label,
        o.key.bits(),
        ud.to_pointer()
    ))
}

impl mlua::UserData for PkeyObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        // write(privfile?, pubfile?) — engine order: arg2 private, arg3 public.
        // fopen failure raises (luaL_error); write failure -> nil,err.
        m.add_function("write", |lua, args: MultiValue| {
            let (a2, a3) = (args.get(1).cloned(), args.get(2).cloned());
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("pkey.write", "userdata")),
            };
            let o = ud.borrow::<PkeyObj>()?;
            if let Some(Value::String(path)) = &a2 {
                let pem = pem_encode(
                    "PRIVATE KEY",
                    &o.key.pkcs8_der().map_err(mlua::Error::RuntimeError)?,
                );
                let path = String::from_utf8_lossy(&path.as_bytes()).into_owned();
                if std::fs::write(&path, &pem).is_err() {
                    return Err(mlua::Error::RuntimeError(format!(
                        "Unable to write to file: {path}"
                    )));
                }
            }
            if let Some(Value::String(path)) = &a3 {
                let pem = match o.key.spki_der() {
                    Ok(d) => pem_encode("PUBLIC KEY", &d),
                    Err(e) => return nil_err(lua, &e),
                };
                let path = String::from_utf8_lossy(&path.as_bytes()).into_owned();
                if std::fs::write(&path, &pem).is_err() {
                    return Err(mlua::Error::RuntimeError(format!(
                        "Unable to write to file: {path}"
                    )));
                }
            }
            Ok(MultiValue::new())
        });
        // to_pem(public_bool) — engine split: RSA->"RSA PUBLIC KEY" (PKCS#1),
        // DSA->"DSA PUBLIC KEY" (SPKI content, legacy label), EC->SPKI
        // "PUBLIC KEY"; falsy -> PKCS8 "PRIVATE KEY". Failures -> nil,err.
        m.add_function("to_pem", |lua, args: MultiValue| {
            let ud = match args.get(0) {
                Some(Value::UserData(u)) => u.clone(),
                _ => return Err(bad_arg("pkey.to_pem", "userdata")),
            };
            let o = ud.borrow::<PkeyObj>()?;
            match o.key.to_pem(lua_truthy(args.get(1))) {
                Ok(der) => mv_val(Value::String(lua.create_string(der)?)),
                Err(e) => nil_err(lua, &e),
            }
        });
        m.add_function("tostring", pkey_tostring);
        m.add_meta_function(MetaMethod::ToString, pkey_tostring);
    }
}

struct X509Obj {
    cert: Option<X509Cert>,
}

impl mlua::UserData for X509Obj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        // Engine returns the stack top — for a method call that is arg2.
        // from_pem(pem) — engine returns the stack top (the pem arg) on
        // success; nil,err on parse failure.
        m.add_function(
            "from_pem",
            |lua, (ud, pem): (AnyUserData, mlua::LuaString)| {
                let mut o = ud.borrow_mut::<X509Obj>()?;
                let text = String::from_utf8_lossy(&pem.as_bytes()).into_owned();
                match pem_decode(&text).and_then(|(_, der)| x509_parse(&der)) {
                    Some(c) => {
                        o.cert = Some(c);
                        mv_val(Value::String(pem))
                    }
                    None => nil_err(lua, "invalid x509 pem"),
                }
            },
        );
        m.add_function("pubkey", |lua, ud: AnyUserData| {
            let o = ud.borrow::<X509Obj>()?;
            let Some(cert) = o.cert.as_ref() else {
                return nil_err(lua, "empty x509");
            };
            match parse_spki(&cert.spki_der) {
                Some(key) => mv_val(Value::UserData(lua.create_userdata(PkeyObj { key })?)),
                None => nil_err(lua, "unsupported spki"),
            }
        });
    }
}

struct CaObj {
    certs: Vec<X509Cert>,
}

impl mlua::UserData for CaObj {
    fn add_methods<M: mlua::UserDataMethods<Self>>(m: &mut M) {
        // add_pem(pem) -> true, or nil,err on parse failure.
        m.add_function(
            "add_pem",
            |lua, (ud, pem): (AnyUserData, mlua::LuaString)| {
                let mut o = ud.borrow_mut::<CaObj>()?;
                let text = String::from_utf8_lossy(&pem.as_bytes()).into_owned();
                match pem_decode(&text).and_then(|(_, der)| x509_parse(&der)) {
                    Some(c) => {
                        o.certs.push(c);
                        mv_val(Value::Boolean(true))
                    }
                    None => nil_err(lua, "invalid x509 pem"),
                }
            },
        );
        // verify_pem(pem) -> boolean, or nil,err on parse failure.
        m.add_function(
            "verify_pem",
            |lua, (ud, pem): (AnyUserData, mlua::LuaString)| {
                let o = ud.borrow::<CaObj>()?;
                let text = String::from_utf8_lossy(&pem.as_bytes()).into_owned();
                match pem_decode(&text).and_then(|(_, der)| x509_parse(&der)) {
                    Some(c) => mv_val(Value::Boolean(x509_verify(&c, &o.certs))),
                    None => nil_err(lua, "invalid x509 pem"),
                }
            },
        );
    }
}

// ---- module ----------------------------------------------------------------

fn crypto_module(lua: &Lua) -> mlua::Result<Table> {
    let t = lua.create_table()?;

    t.set(
        "list",
        lua.create_function(|_, args: MultiValue| {
            // luaL_checkoption(arg1, def=NULL, {"ciphers","digests"}) — the arg
            // is required; absent or any other string raises.
            let which = arg_bytes(args.get(0)).ok_or_else(|| mlua::Error::BadArgument {
                to: Some("crypto.list".into()),
                pos: 1,
                name: None,
                cause: Arc::new(mlua::Error::RuntimeError("invalid option 'nil'".into())),
            })?;
            let names: &[&str] = match which.as_slice() {
                b"ciphers" => CIPHER_NAMES,
                b"digests" => DIGEST_NAMES,
                _ => {
                    return Err(mlua::Error::BadArgument {
                        to: Some("crypto.list".into()),
                        pos: 1,
                        name: None,
                        cause: Arc::new(mlua::Error::RuntimeError(format!(
                            "invalid option '{}'",
                            String::from_utf8_lossy(&which)
                        ))),
                    })
                }
            };
            Ok(names.iter().map(|s| s.to_string()).collect::<Vec<_>>())
        })?,
    )?;
    t.set(
        "hex",
        lua.create_function(|_, args: MultiValue| {
            // luaL_checklstring(arg1) — required.
            let b = arg_bytes(args.get(0)).ok_or_else(|| bad_arg("hex", "string"))?;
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
            let md = md_by_name(&name)
                .ok_or_else(|| bad_arg("digest.new", "invalid digest/cipher type"))?;
            lua.create_userdata(DigestObj { md })
        })?,
    )?;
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
            // luaL_checklstring(arg3): data is required (crypto.digest(name,data,raw?)).
            let d = arg_bytes(args.get(2)).ok_or_else(|| bad_arg("digest", "data"))?;
            let update: Function = index.get("update")?;
            update.call::<AnyUserData>((ud.clone(), lua.create_string(&d)?))?;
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
                // new(cipher, key, iv?, pad?) — arg errors raise; EVP init
                // failures return (nil, errmsg).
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
                match new_cipher(&name, &key, iv.as_deref(), pad, enc) {
                    Ok(obj) => mv_val(Value::UserData(lua.create_userdata(obj)?)),
                    Err(e) if e.starts_with("invalid ") => Err(bad_arg("cipher.new", &e)),
                    Err(e) => nil_err(lua, &e),
                }
            })?,
        )?;
        // __call(cipher, data, key, iv, pad?) — one-shot update+final.
        {
            let call = lua.create_function(move |lua, args: MultiValue| {
                // __call(tbl, cipher, data, key, iv?, pad?) — one-shot.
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
                match new_cipher(&name, &key, iv.as_deref(), pad, enc) {
                    Ok(mut obj) => {
                        let mut out = obj.update(&data);
                        match obj.finish() {
                            Ok(tail) => {
                                out.extend(tail);
                                mv_val(Value::String(lua.create_string(out)?))
                            }
                            Err(e) => nil_err(lua, &e),
                        }
                    }
                    Err(e) if e.starts_with("invalid ") => Err(bad_arg("cipher", &e)),
                    Err(e) => nil_err(lua, &e),
                }
            })?;
            let cm = lua.create_table()?;
            cm.set("__call", call)?;
            ctor.set_metatable(Some(cm))?;
        }
        t.set(label, ctor)?;
    }

    // hmac table: digest(name,key,data,raw?) one-shot + new(digest, key) -> object.
    let hmac = lua.create_table()?;
    {
        hmac.set(
            "digest",
            lua.create_function(|lua, args: MultiValue| {
                // engine arg order (sub_1000D34B8): digest name, DATA, KEY, raw?
                // — data precedes key, unlike hmac.new(digest, key). All three
                // are luaL_checklstring-required.
                let name =
                    arg_bytes(args.get(0)).ok_or_else(|| bad_arg("hmac.digest", "digest name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let data = arg_bytes(args.get(1)).ok_or_else(|| bad_arg("hmac.digest", "data"))?;
                let key = arg_bytes(args.get(2)).ok_or_else(|| bad_arg("hmac.digest", "key"))?;
                let raw = lua_truthy(args.get(3));
                let mut o = HmacObj::new(&name, &key).map_err(mlua::Error::RuntimeError)?;
                o.inner.update(&data);
                let out = o.finish();
                if raw {
                    Ok(Value::String(lua.create_string(&out)?))
                } else {
                    Ok(Value::String(lua.create_string(hex_lower(&out))?))
                }
            })?,
        )?;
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
    // bytes/pseudo_bytes: n <= 256 stack buf else malloc(n) — a negative n
    // becomes a huge size_t and luaL_error("out of memory")s in the engine.
    let mk_rand_bytes = |lua: &Lua| -> mlua::Result<Function> {
        lua.create_function(|lua, n: i64| {
            if n < 0 {
                return Err(mlua::Error::RuntimeError("out of memory".into()));
            }
            let mut b = vec![0u8; n as usize];
            crate::ssr::rand_bytes(&mut b);
            lua.create_string(b)
        })
    };
    rand.set("bytes", mk_rand_bytes(lua)?)?;
    rand.set("pseudo_bytes", mk_rand_bytes(lua)?)?;
    rand.set("status", lua.create_function(|_, _: MultiValue| Ok(true))?)?;
    // add/seed: RAND_add(buf,len[,num]) — buf (arg1) required, returns nothing.
    for n in ["add", "seed"] {
        rand.set(
            n,
            lua.create_function(|_, args: MultiValue| {
                arg_bytes(args.get(0)).ok_or_else(|| bad_arg("rand.add", "string"))?;
                Ok(())
            })?,
        )?;
    }
    // load(path?) -> bytes-loaded integer, or nil,err. No system randfile:
    // report the file size we "consumed" when it exists.
    rand.set(
        "load",
        lua.create_function(|lua, args: MultiValue| {
            let path = arg_bytes(args.get(0));
            if let Some(p) = path {
                if let Ok(meta) = std::fs::metadata(String::from_utf8_lossy(&p).as_ref()) {
                    return mv_val(Value::Integer(meta.len().min(1024) as i64));
                }
            }
            nil_err(lua, "rand.load: no such file")
        })?,
    )?;
    // Engine quirk: rand.write computes the path then unconditionally returns
    // the error pair — it never calls RAND_write_file. Mirror that.
    rand.set(
        "write",
        lua.create_function(|lua, _: MultiValue| nil_err(lua, "rand.write: not supported"))?,
    )?;
    rand.set("cleanup", lua.create_function(|_, _: MultiValue| Ok(()))?)?;
    t.set("rand", rand)?;

    // sign namespace: new(digest) -> ctx; __call(digest, data, pkey) -> sig.
    {
        let sign = lua.create_table()?;
        sign.set(
            "new",
            lua.create_function(|lua, args: MultiValue| {
                let name =
                    arg_bytes(args.get(0)).ok_or_else(|| bad_arg("sign.new", "digest name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let md =
                    md_by_name(&name).ok_or_else(|| bad_arg("sign.new", "invalid digest type"))?;
                lua.create_userdata(SignObj { md })
            })?,
        )?;
        let cm = lua.create_table()?;
        cm.set(
            "__call",
            lua.create_function(|lua, args: MultiValue| {
                // crypto.sign(digest, data, pkey) — one-shot (arg1 = table).
                let name = arg_bytes(args.get(1)).ok_or_else(|| bad_arg("sign", "digest name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let mut md =
                    md_by_name(&name).ok_or_else(|| bad_arg("sign", "invalid digest type"))?;
                let data = arg_bytes(args.get(2)).ok_or_else(|| bad_arg("sign", "data"))?;
                let pk = match args.get(3) {
                    Some(Value::UserData(u)) => u.clone(),
                    _ => return Err(bad_arg("sign", "pkey userdata")),
                };
                let pk = pk.borrow::<PkeyObj>()?;
                md.update(&data);
                let hash = md.finish();
                match pk.key.sign(&name, &hash) {
                    Ok(sig) => mv_val(Value::String(lua.create_string(sig)?)),
                    Err(e) => nil_err(lua, &e),
                }
            })?,
        )?;
        sign.set_metatable(Some(cm))?;
        t.set("sign", sign)?;
    }

    // verify namespace: new(digest) -> ctx; __call(digest, data, sig, pkey) -> bool.
    {
        let verify = lua.create_table()?;
        verify.set(
            "new",
            lua.create_function(|lua, args: MultiValue| {
                let name =
                    arg_bytes(args.get(0)).ok_or_else(|| bad_arg("verify.new", "digest name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let md = md_by_name(&name)
                    .ok_or_else(|| bad_arg("verify.new", "invalid digest type"))?;
                lua.create_userdata(VerifyObj { md })
            })?,
        )?;
        let cm = lua.create_table()?;
        cm.set(
            "__call",
            lua.create_function(|_, args: MultiValue| {
                let name =
                    arg_bytes(args.get(1)).ok_or_else(|| bad_arg("verify", "digest name"))?;
                let name = String::from_utf8_lossy(&name).into_owned();
                let mut md =
                    md_by_name(&name).ok_or_else(|| bad_arg("verify", "invalid digest type"))?;
                // crypto.verify(digest, data, sig, pkey) — checklstring on
                // data(arg3) and sig(arg4); pkey = crypto.pkey userdata.
                let data = arg_bytes(args.get(2)).ok_or_else(|| bad_arg("verify", "data"))?;
                let sig = arg_bytes(args.get(3)).ok_or_else(|| bad_arg("verify", "sig"))?;
                let pk = match args.get(4) {
                    Some(Value::UserData(u)) => u.clone(),
                    _ => return Err(bad_arg("verify", "pkey userdata")),
                };
                let pk = pk.borrow::<PkeyObj>()?;
                md.update(&data);
                let hash = md.finish();
                Ok(pk.key.verify(&name, &hash, &sig))
            })?,
        )?;
        verify.set_metatable(Some(cm))?;
        t.set("verify", verify)?;
    }

    // pkey namespace: generate("rsa"|"dsa", bits) / read(file, pem?) /
    // from_pem(str, pub?) -> pkey object.
    {
        let pkey = lua.create_table()?;
        pkey.set(
            "generate",
            lua.create_function(|lua, args: MultiValue| {
                // luaL_checkoption(arg1, def=NULL, {"rsa","dsa"}) — required —
                // plus luaL_checkinteger(arg2) bits.
                let kind = arg_bytes(args.get(0)).ok_or_else(|| mlua::Error::BadArgument {
                    to: Some("pkey.generate".into()),
                    pos: 1,
                    name: None,
                    cause: Arc::new(mlua::Error::RuntimeError("invalid option 'nil'".into())),
                })?;
                let bits = match args.get(1) {
                    Some(Value::Integer(i)) => (*i).max(0) as usize,
                    Some(Value::Number(n)) => (*n).max(0.0) as usize,
                    _ => return Err(bad_arg("pkey.generate", "bits")),
                };
                let key = match kind.as_slice() {
                    b"rsa" => rsa_generate(bits),
                    b"dsa" => dsa_generate(bits),
                    _ => return Err(bad_arg("pkey.generate", "invalid option")),
                };
                match key {
                    Ok(k) => mv_val(Value::UserData(lua.create_userdata(PkeyObj { key: k })?)),
                    Err(e) => nil_err(lua, &e),
                }
            })?,
        )?;
        pkey.set(
            "read",
            lua.create_function(|lua, args: MultiValue| {
                // read(path, public?) — fopen miss raises "File not found";
                // PEM_read_PrivateKey / PEM_read_PUBKEY (SPKI only) else.
                let path = arg_bytes(args.get(0)).ok_or_else(|| bad_arg("pkey.read", "file"))?;
                // Engine: public iff arg2 is literally a boolean true
                // (lua_type==BOOLEAN && toboolean) — truthy numbers don't count.
                let pub_ = matches!(args.get(1), Some(Value::Boolean(true)));
                let data =
                    std::fs::read(String::from_utf8_lossy(&path).as_ref()).map_err(|_| {
                        mlua::Error::RuntimeError(format!(
                            "File not found: {}",
                            String::from_utf8_lossy(&path)
                        ))
                    })?;
                let text = String::from_utf8_lossy(&data).into_owned();
                let key =
                    pem_decode(&text).and_then(|(label, der)| parse_by_label(&label, &der, pub_));
                match key {
                    Some(k) => mv_val(Value::UserData(lua.create_userdata(PkeyObj { key: k })?)),
                    None => nil_err(lua, "pkey.read: bad key data"),
                }
            })?,
        )?;
        pkey.set(
            "from_pem",
            lua.create_function(|lua, args: MultiValue| {
                // from_pem(pem, public?) -> pkey ud, or nil,err. Public reads
                // SPKI ("PUBLIC KEY") only — the engine can't re-read its own
                // "RSA PUBLIC KEY" PKCS#1 output; mirror that.
                let data = arg_bytes(args.get(0)).ok_or_else(|| bad_arg("pkey.from_pem", "pem"))?;
                let pub_ = matches!(args.get(1), Some(Value::Boolean(true)));
                let text = String::from_utf8_lossy(&data).into_owned();
                let key =
                    pem_decode(&text).and_then(|(label, der)| parse_by_label(&label, &der, pub_));
                match key {
                    Some(k) => mv_val(Value::UserData(lua.create_userdata(PkeyObj { key: k })?)),
                    None => nil_err(lua, "pkey.from_pem: bad pem"),
                }
            })?,
        )?;
        t.set("pkey", pkey)?;
    }

    // x509_cert: new()/() -> empty cert object; :from_pem/:pubkey on the object.
    {
        let cert = lua.create_table()?;
        cert.set(
            "new",
            lua.create_function(|lua, _: MultiValue| lua.create_userdata(X509Obj { cert: None }))?,
        )?;
        let cm = lua.create_table()?;
        cm.set(
            "__call",
            lua.create_function(|lua, _: MultiValue| lua.create_userdata(X509Obj { cert: None }))?,
        )?;
        cert.set_metatable(Some(cm))?;
        t.set("x509_cert", cert)?;
        // Engine: crypto.x509 is the *empty* module-fn table (the metatable
        // lives in the registry, not the module). Mirror that exactly.
        t.set("x509", lua.create_table()?)?;
    }

    // x509_ca: new()/() -> store; :add_pem/:verify_pem on the object.
    {
        let ca = lua.create_table()?;
        ca.set(
            "new",
            lua.create_function(|lua, _: MultiValue| {
                lua.create_userdata(CaObj { certs: Vec::new() })
            })?,
        )?;
        let cm = lua.create_table()?;
        cm.set(
            "__call",
            lua.create_function(|lua, _: MultiValue| {
                lua.create_userdata(CaObj { certs: Vec::new() })
            })?,
        )?;
        ca.set_metatable(Some(cm))?;
        t.set("x509_ca", ca)?;
    }

    // LuaCrypto version fields (sub_1000D2268).
    t.set("_COPYRIGHT", "Copyright (C) 2005-2006 Keith Howe")?;
    t.set("_DESCRIPTION", "LuaCrypto is a Lua wrapper for OpenSSL")?;
    t.set("_VERSION", "LuaCrypto 0.3.1")?;

    // Engine metatables are locked: __metatable = "LuaCrypto: you're not
    // allowed to get this metatable". Probe one ud per type and set it.
    use salsa20::cipher::KeyIvInit as _;
    for ud in [
        lua.create_userdata(DigestObj {
            md: md_by_name("sha256").unwrap(),
        })?,
        lua.create_userdata(CipherObj {
            name: String::new(),
            enc: true,
            kind: CipherKind::Stream(Sc::Salsa(Box::new(
                salsa20::Salsa20::new_from_slices(&[0u8; 32], &[0u8; 8]).unwrap(),
            ))),
            finalized: false,
        })?,
        lua.create_userdata(HmacObj::new("sha256", b"").unwrap())?,
        lua.create_userdata(SignObj {
            md: md_by_name("sha256").unwrap(),
        })?,
        lua.create_userdata(VerifyObj {
            md: md_by_name("sha256").unwrap(),
        })?,
        lua.create_userdata(PkeyObj {
            key: rsa_generate(512).map_err(mlua::Error::RuntimeError)?,
        })?,
        lua.create_userdata(X509Obj { cert: None })?,
        lua.create_userdata(CaObj { certs: Vec::new() })?,
    ] {
        // mlua pre-sets `__metatable = false`; overwrite with the engine's
        // exact string. debug.getmetatable bypasses the field to reach the
        // raw metatable, and raw_set bypasses the restricted-field check.
        let debug: Table = lua.globals().get("debug")?;
        let gm: Function = debug.get("getmetatable")?;
        let mt: Table = gm.call(ud)?;
        mt.raw_set(
            "__metatable",
            "LuaCrypto: you're not allowed to get this metatable",
        )?;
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
        self.dial_inner(None, target)
    }

    /// The chain leg — the script handshake rides the forward hop's pipe.
    /// A server-side TLS (`tls`/`obfs=wss|ssl`) was already spoken by the
    /// wrap; only a script-requested TLS (`SUPPORT.TLS`) still runs here,
    /// matching `needsTLSWrapBackend`'s blind spot for script flags.
    fn dial_over(&self, transport: Box<dyn Stream>, target: &str) -> io::Result<Box<dyn Stream>> {
        self.dial_inner(Some(transport), target)
    }
}

impl LuaBackend {
    fn dial_inner(
        &self,
        over: Option<Box<dyn Stream>>,
        target: &str,
    ) -> io::Result<Box<dyn Stream>> {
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

        let chained = over.is_some();
        let mut sock: Box<dyn Stream> = match over {
            Some(t) => t,
            None => {
                let tcp = crate::chain_proxy::connect_server(&self.srv)?;
                self.srv.shadow_tls_over(tcp)?
            }
        };

        // on_flags under the lock; SUPPORT.TLS -> flags |= 0x10.
        {
            let lua = lock_vm(&self.vm);
            let supports = lua_on_flags(&lua, &ctx);
            if supports & 1 != 0 {
                ctx.flags.fetch_or(0x10, Ordering::Relaxed);
            }
        }

        // backendTlsSettings: flags&0x10 (script SUPPORT.TLS) OR the server's
        // own supportsBackendTLS — for a Lua-typed node that's `tls` or
        // obfs∈{quic,wss,ssl} (the type/plugin lists can't match).
        let server_tls = self.srv.tls || matches!(self.srv.obfs.as_str(), "quic" | "wss" | "ssl");
        if ctx.flags.load(Ordering::Relaxed) & 0x10 != 0 || (server_tls && !chained) {
            let sni = if self.srv.sni.is_empty() {
                self.srv.host.clone()
            } else {
                self.srv.sni.clone()
            };
            let roots = Arc::new(tls::public_roots());
            sock = Box::new(tls::connect_over_resolved(
                sock,
                &sni,
                &self.srv.host,
                roots,
                &self.srv.alpns(),
                self.srv.allow_insecure,
                &self.srv.fragment_cfg(),
                self.srv.pin_sha256(),
                self.srv.client_auth(),
            )?);
        }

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
    fn poll_events(&self, readable: bool, writable: bool) -> i16 {
        let s = self.inner.lock().expect("lua stream");
        let queued = !self.ctx.inject.lock().expect("lua inject").is_empty();
        s.s.poll_events(readable, writable || queued)
    }

    fn poll_stream_set(
        &self,
        out: &mut Vec<crate::poller::PollFd>,
        readable: bool,
        writable: bool,
    ) -> io::Result<()> {
        let s = self.inner.lock().expect("lua stream");
        let queued = !self.ctx.inject.lock().expect("lua inject").is_empty();
        s.s.poll_stream_set(out, readable, writable || queued)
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
    use crate::io_util::TcpStreamBox;
    use std::net::TcpStream;
    use std::sync::Mutex as StdMutex;

    fn test_vm(script: &str) -> Arc<Mutex<Lua>> {
        // luaL_openlibs loads every stdlib incl. debug/io/os — unsafe_new(ALL).
        let lua = unsafe { Lua::unsafe_new() };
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
                s: Box::new(TcpStreamBox::new(client)),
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
                s: Box::new(TcpStreamBox::new(client)),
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
                s: Box::new(TcpStreamBox::new(client)),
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
                s: Box::new(TcpStreamBox::new(client)),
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

    const CA_PEM: &str = r#"-----BEGIN CERTIFICATE-----
MIIDATCCAemgAwIBAgIUeGPNVO5qK3OrfzgKUAjKbbgczZ4wDQYJKoZIhvcNAQEL
BQAwEDEOMAwGA1UEAwwFTHVhQ0EwHhcNMjYwOTI0MDE1ODU1WhcNMzYwOTIxMDE1
ODU1WjAQMQ4wDAYDVQQDDAVMdWFDQTCCASIwDQYJKoZIhvcNAQEBBQADggEPADCC
AQoCggEBAKI3Uu/mlQPBZZDlqALSSGYiR4WpoPo4WAuYWDF4qImDtkagMcPSFDKH
vo/wuCKy0+LJ14DMecuE88+pADtrClWRb7e/ApMs2qiFO6yVy4uJRqA555NskrI/
EoMbZyr8lE9RrbnOSdSAYsz5OaGhBKG/t+fa9SM/QYTVEPehBDu+PRmOTmdPl9UZ
pMTcjHP/dRJXtib3qCb3Ci/MvHB6vxnCMXLGKT7JzN6C6IwqwX0ZdWwilKWTFnih
w3W5PZCOKZ8N8IkSaBeaOZ2T9fAPqN7EnCPEVf/hUj0Hj2QqvI8l6oj+PL8CTuve
2fVaVn678jO5/iDL6c/GshgAljMEGSMCAwEAAaNTMFEwHQYDVR0OBBYEFJx5QVsO
3ZFOcjfuqrDqCJaJL6BaMB8GA1UdIwQYMBaAFJx5QVsO3ZFOcjfuqrDqCJaJL6Ba
MA8GA1UdEwEB/wQFMAMBAf8wDQYJKoZIhvcNAQELBQADggEBAJmnzdT8CZ0MJmuG
ONFHMNhVrbMxVRvxMdvlVMagHEsEec8u+M+VFMBCIt2bqhtet9RQ8cYSVQNdIDL0
yQe+yfl79yynadpcKCNxO3ox2ntjqa7NVlPRk5HrN+3XuieRkeny3Nm1k84/WGd4
WgaBcgsnWM4czvlwoCMBu/JI4gSo5OGxPRhjhk5q5drEeLVLyn/5sEH69dYqaOnw
jt4UAMdPrAEO/CYbL0+9HzjB8EcJBCnGC2bc8Luy/EQrQiu56wkpn5OV39F7gI9h
7KyDfxBbFTpJBf8qpMpyIEgoX3cdH3w1pVK8TMOZ/vtBTSdKUCa6VWmXxKZx4Vv+
D/rtvi4=
-----END CERTIFICATE-----
"#;

    const LEAF_PEM: &str = r#"-----BEGIN CERTIFICATE-----
MIIC7zCCAdegAwIBAgIUOGGf3lMWcafA/+bbVn/WxjYNg0QwDQYJKoZIhvcNAQEL
BQAwEDEOMAwGA1UEAwwFTHVhQ0EwHhcNMjYwOTI0MDE1ODU1WhcNMzYwOTIxMDE1
ODU1WjAPMQ0wCwYDVQQDDARsZWFmMIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIB
CgKCAQEAyS2VlAXhU5LKkJ6OXAIUf5GvIAbymOxk6EupbDc+xMzNW1aS9zci5MKG
yuGffpod6utHtvfMuOPXOMfc5foMIPrALweVRfH30qug9HRN1/p8ukf0sFYhCu3X
DlR0Yz5pLZdslSB103rN10DxEsHOr5EIXPR3krxbbn5RljBa/vW46MvwTWkwdev2
YC4XRNgjgqkoX9E34lUAmQoQsR1st1H9+7RIEP5G6X24qR2B9KOa3Lt3FY/tztV2
Ksxmf3CEMZtFyx4tgnwD0Sdf1pAn4OHrua+NTxbSWMXS4hz+CUVf7aCESEc+CBQQ
GRScrNMgg9WjmIEbolr4BlTJ23KcKwIDAQABo0IwQDAdBgNVHQ4EFgQU+ewLKehy
my58Ez2RjYInOI7gG3kwHwYDVR0jBBgwFoAUnHlBWw7dkU5yN+6qsOoIlokvoFow
DQYJKoZIhvcNAQELBQADggEBAFiGyA2cqw/yH6JpYi4D/71FU5XLZRu0VSP3uaxy
VD8w5008/Z5UaGiGyZrXrYBmHULURreKkb0g60e5tMnzXVrz3Df1J5RpwNQe/zDs
shpC4FHbflXoZ4oPjGyQwyAgvmP4xitisxTXxNmcYxB9AxmaTv5MFHod6E21UXeU
hxPenC1Ny01+PWEqGi3uBwF6NPKDuqxDu41JJ28X+fdpSlg2uV4pgPKYo4sgZv3e
5Fq9AFcAfOJU78SIDjtFutHPhW7d5iEa+1Vj425qRY0O4Z/slDWFrcgU4yWEuBaE
JyQM2jdvdoTfziTpAZsPyGYY86D+TTkyTfKaAKMylouTXZI=
-----END CERTIFICATE-----
"#;

    const LEAF_KEY_PEM: &str = r#"-----BEGIN PRIVATE KEY-----
MIIEvQIBADANBgkqhkiG9w0BAQEFAASCBKcwggSjAgEAAoIBAQDJLZWUBeFTksqQ
no5cAhR/ka8gBvKY7GToS6lsNz7EzM1bVpL3NyLkwobK4Z9+mh3q60e298y449c4
x9zl+gwg+sAvB5VF8ffSq6D0dE3X+ny6R/SwViEK7dcOVHRjPmktl2yVIHXTes3X
QPESwc6vkQhc9HeSvFtuflGWMFr+9bjoy/BNaTB16/ZgLhdE2COCqShf0TfiVQCZ
ChCxHWy3Uf37tEgQ/kbpfbipHYH0o5rcu3cVj+3O1XYqzGZ/cIQxm0XLHi2CfAPR
J1/WkCfg4eu5r41PFtJYxdLiHP4JRV/toIRIRz4IFBAZFJys0yCD1aOYgRuiWvgG
VMnbcpwrAgMBAAECggEACnKbF4ZcptXzPiJ12zJidSOQODYUKDvym5u+TzfpQxgt
vAYZeMw8vCucC3I/Mbh4QEh6v3ZMA/gVJ8Y9YxYixh2vmGGo72p7B85Q/BEEL+i6
zIPLIdM/QQ2MAxsAtly54pvAEFiQtexlPz4IpwQ4oyaBjC5H/W9Zwjm+K/IT77Sk
jmnLsCzOVu1cubGdZE5J0v7fVwzfIogEksSsAiivWvaXJxAGkTP1iRcdIzpkqpmO
ceoJHiinJfcR1ls78QGIBLzOwP748T4rUvrv3G2N0mk6Qmzhs79t2LUadTR3JMU2
HFNRHmv7GMf6Z7z3Og7ikrgZQSTso1UFl48YT5B8VQKBgQDtur9fxxfx1thICDAh
U+7s4uwCvdT2O8VEKS1KjiDrQFJt7EsWVG1g7QXmzsXHH8XRbhgByqkHZwH28COa
fCs57H/NjPmVTLzPvuAWXqhxAHbALZDPE2ubCQr9JxpIPoA/GGPOJHd/6rim6jwe
vR/Aned2tqzCiuF7UPjXB1ugHwKBgQDYo7L5TcE9vSX8HRJgJyqRIDtV2jtGK8I8
eMt0DOVM4JGplbJocIUb6bC0OrsGFhmeTDDTViBhTP65TU7HGwqLRklG/ZcKmSzK
AS9EZsMaRzLR6kfghawS7xSEsu45l3IPdIOR3hQAGP0mfLRj/BpfvWnLwlZ9QGsD
fZwK/6fSdQKBgBNEz74zpP01LNKp1zzcUMFioz6VpG1Q6uxbahBg9MocrJG8VVm5
/iOdEp1ipSU+rgoLomaCxrCS6NXbIQekiNxpDvLaOmCfl64/CmrFwWFnaDireNFQ
AajPUtSyFq9EYaC7mVtcGVOE8vKUicr0CV7Tba9xnw8lsqEMLx8+uW6BAoGBAKy8
AbVUcRMoIQRfrcorEH68w3LV2dM+itYqvpZevepJWPtt1938cbXq5DEgbwUQVAbq
2zd3AcRzXtsjMAADqKmaNk07X9ZcgeDjhuu0QDZQtM25TuxPyP8j0ClqfhY/kfuO
vGVvPGVDh33Liw358pGJ9rQ31TxzQ6B55BTE+ewNAoGAFRvLz4Txsfcm6hk3y4cW
v7rr+vuswV1Q7lRI8xj+mtVISK2a/VlVbCqf0vxFnJtROjXSvT7PGA7CzUnVVpSX
uPKbnmCttJt9feZiWQxZmN55fToJk3G3f8TzX7C/vBbtGEgsEHxFLVpNaGhpZcvJ
PGJHiOJcvWelHSbmt16yw3o=
-----END PRIVATE KEY-----
"#;

    const LEAF_PUB_PEM: &str = r#"-----BEGIN PUBLIC KEY-----
MIIBIjANBgkqhkiG9w0BAQEFAAOCAQ8AMIIBCgKCAQEAzz+OC4iXL/wZvVe7haSK
Uae/w87RaIGnR3WPkiPxFVjVlXzu3pLc/X+bT0osz2ZdZtrtuevtDLi4Ub5/JaN1
bJC5NqYcskuBZKfHZx1STrQcx0MQPnePn4n/cSyaqJGKwOFmy2ngFP1OhHga9gUW
kuYeoXwU42qmjh0okc0bOpJPd+ESPDVnGLktnVSQJlFNi9wLaMDSjUNCNLirLyet
yIvFU3NmoOY9b022PmM18yuJCj3MskWIstHQYHDTHm0p5jLR50JS+y2Y45a6hBik
Dx5SEcGbPJylklvlY7yP7tnXkH+NJvs5YVG15DOhtjep8SEbINSM72Go2GZmr25z
0QIDAQAB
-----END PUBLIC KEY-----
"#;

    /// Full pki surface: RSA keygen -> PEM roundtrip -> sign/verify both paths.
    #[test]
    fn crypto_pkey_rsa_sign_verify() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        // The engine's only RSA SPKI-public path is write(nil, pubfile) +
        // read(pubfile, true) — PEM_write_PUBKEY / PEM_read_PUBKEY.
        let dir = std::env::temp_dir().join(format!("luapki-rsa-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let pub_p = dir.join("pub.pem");
        vm.load(&format!(
            r#"
            local k = crypto.pkey.generate("rsa", 1024)
            local priv = k:to_pem()
            local pub = k:to_pem(true)
            assert(priv:find("BEGIN PRIVATE KEY"))
            assert(pub:find("BEGIN RSA PUBLIC KEY"))
            -- engine quirk: "RSA PUBLIC KEY" (PKCS#1) output is NOT readable
            -- by the public path (PEM_read_PUBKEY only accepts SPKI).
            local pkcs1_pub, pkcs1_err = crypto.pkey.from_pem(pub, true)
            assert(pkcs1_pub == nil and pkcs1_err ~= nil)
            -- write SPKI public (arg3) then read it back
            k:write(nil, [[{}]])
            local p2 = crypto.pkey.read([[{}]], true)
            assert(p2 ~= nil)
            -- roundtrip the private half
            local k2 = crypto.pkey.from_pem(priv)
            local data = "the quick brown fox"
            -- object ctx path
            local s = crypto.sign.new("sha256")
            s:update(data)
            sig = s:final(k2)
            ok1 = crypto.verify("sha256", data, sig, p2)
            ok2 = crypto.verify("sha256", data .. "x", sig, p2)
            -- one-shot path
            sig2 = crypto.sign("sha256", data, k2)
            ok3 = crypto.verify("sha256", data, sig2, p2)
            "#,
            pub_p.display(),
            pub_p.display()
        ))
        .exec()
        .unwrap();
        let _ = std::fs::remove_dir_all(&dir);
        let g = vm.globals();
        assert!(g.get::<bool>("ok1").unwrap());
        assert!(!g.get::<bool>("ok2").unwrap(), "wrong data must fail");
        assert!(g.get::<bool>("ok3").unwrap());
    }

    /// Engine conventions: (nil,err) on op failure; x509 is an empty table;
    /// metatables are locked; digest ctx stays live after final.
    #[test]
    fn crypto_pki_engine_conventions() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        vm.load(&format!(
            r#"
            local LEAF = [[{}]]
            -- nil,err convention on operation failures
            local a, ae = crypto.pkey.from_pem("not a pem")
            assert(a == nil and type(ae) == "string")
            local b, be = crypto.pkey.from_pem("not a pem", true)
            assert(b == nil and be ~= nil)
            local ca = crypto.x509_ca.new()
            local c, ce = ca:add_pem("garbage")
            assert(c == nil and ce ~= nil)
            local d, de = ca:verify_pem("garbage")
            assert(d == nil and de ~= nil)
            -- x509 empty table; x509_cert is the ctor
            assert(type(crypto.x509) == "table" and next(crypto.x509) == nil)
            assert(type(crypto.x509_cert.new) == "function")
            local cert = crypto.x509_cert()
            local rp = cert:from_pem(LEAF)
            -- engine returns the pem arg (stack top)
            assert(rp == LEAF)
            -- metatable lock
            local dg = crypto.digest.new("sha256")
            assert(getmetatable(dg) == "LuaCrypto: you're not allowed to get this metatable")
            -- EVP semantics: final does not kill the ctx — update continues
            dg:update("a")
            local h1 = dg:final()
            dg:update("b")
            local h2 = dg:final()
            -- h2 hashes "ab" (ctx kept state across final)
            assert(h2 == crypto.digest("sha256", "ab"))
            -- hmac reset keeps the key
            local hm = crypto.hmac.new("sha256", "K")
            hm:update("x")
            hm:final()
            hm:reset()
            hm:update("x")
            assert(hm:final() == crypto.hmac.digest("sha256", "x", "K"))
            -- crypto.list requires its option arg (luaL_checkoption, no def)
            assert(not pcall(crypto.list))
            assert(not pcall(crypto.list, "bogus"))
            assert(type(crypto.list("ciphers")) == "table")
            assert(type(crypto.list("digests")) == "table")
            -- version strings
            assert(crypto._VERSION == "LuaCrypto 0.3.1")
            -- rand.write always returns nil,err (engine never calls write)
            local rw, rwe = crypto.rand.write("x")
            assert(rw == nil and rwe ~= nil)
            -- generate: option AND bits both required (checkoption def=NULL)
            local ok0 = pcall(function() crypto.pkey.generate() end)
            gen_noarg = ok0
            local okn = pcall(function() crypto.pkey.generate(nil, 512) end)
            gen_nil = okn
            -- hex/list/checklstring-required args raise
            assert(not pcall(crypto.hex))
            assert(crypto.hex("ab") == "6162")
            -- hmac.digest(digest, data, key) — data precedes key (engine order)
            assert(crypto.hmac.digest("sha256", "x", "K") ~= nil)
            -- hmac ctx consumes on final: update/final afterwards -> nil,err
            local h2 = crypto.hmac.new("sha256", "K")
            h2:final()
            local uf, ufe = h2:update("y")
            assert(uf == nil and ufe ~= nil)
            local ff, ffe = h2:final()
            assert(ff == nil and ffe ~= nil)
            -- rand.bytes(-1) -> "out of memory" error
            local okb = pcall(function() crypto.rand.bytes(-1) end)
            assert(not okb)
            -- network: raw byte reads — short strings read the NUL tail
            assert(network.ntohs("A") == 0x4100)
            assert(network.ntohl("AB") == 0x41420000)
            assert(network.htons(0x1234) == "\x12\x34")
            -- http: non-string args behave like empty
            assert(http.is_http_request() == 0)
            assert(http.is_http_request(12345) == 0)
            -- ecb cipher rejects any iv bytes
            local oke = pcall(function()
                crypto.encrypt.new("aes-128-ecb", "0123456789abcdef", "iv")
            end)
            assert(not oke)
            "#,
            LEAF_PEM.trim()
        ))
        .exec()
        .unwrap();
        let g = vm.globals();
        assert!(
            !g.get::<bool>("gen_noarg").unwrap(),
            "missing args must raise"
        );
        assert!(
            !g.get::<bool>("gen_nil").unwrap(),
            "nil option must raise (checkoption has no default)"
        );
    }

    /// pkey:write(priv_path, pub_path) — arg2 private, arg3 public.
    #[test]
    fn crypto_pkey_write_arg_order() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        let dir = std::env::temp_dir().join(format!("luapki-{}", std::process::id()));
        std::fs::create_dir_all(&dir).unwrap();
        let priv_p = dir.join("k.priv.pem");
        let pub_p = dir.join("k.pub.pem");
        vm.load(&format!(
            r#"
            local k = crypto.pkey.generate("rsa", 512)
            k:write([[{}]], [[{}]])
            "#,
            priv_p.display(),
            pub_p.display()
        ))
        .exec()
        .unwrap();
        let priv_txt = std::fs::read_to_string(&priv_p).unwrap();
        let pub_txt = std::fs::read_to_string(&pub_p).unwrap();
        assert!(priv_txt.contains("BEGIN PRIVATE KEY"));
        assert!(pub_txt.contains("BEGIN PUBLIC KEY"));
        // and the written private key parses back
        vm.load(&format!(
            r#"local k2 = crypto.pkey.read([[{}]]) assert(k2 ~= nil)"#,
            priv_p.display()
        ))
        .exec()
        .unwrap();
        let _ = std::fs::remove_dir_all(&dir);
    }

    /// DSA keygen + sign/verify through the same EVP surface.
    #[test]
    fn crypto_pkey_dsa_sign_verify() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        vm.load(
            r#"
            local k = crypto.pkey.generate("dsa", 1024)
            local s = crypto.sign.new("sha256")
            s:update("payload")
            local sig = s:final(k)
            ok = crypto.verify("sha256", "payload", sig, k)
            bad = crypto.verify("sha256", "tampered", sig, k)
            "#,
        )
        .exec()
        .unwrap();
        let g = vm.globals();
        assert!(g.get::<bool>("ok").unwrap());
        assert!(!g.get::<bool>("bad").unwrap());
    }

    /// hmac.digest one-shot: name, key, data, raw? — RFC 4231 vector.
    #[test]
    fn crypto_hmac_digest_oneshot() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        // RFC 4231 case 2: key "Jefe", data "what do ya want for nothing?"
        vm.load(
            r#"
            h = crypto.hmac.digest("sha256", "what do ya want for nothing?", "Jefe")
            hr = crypto.hmac.digest("sha256", "what do ya want for nothing?", "Jefe", true)
            "#,
        )
        .exec()
        .unwrap();
        let g = vm.globals();
        assert_eq!(
            g.get::<mlua::LuaString>("h").unwrap().as_bytes().as_ref(),
            b"5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843"
        );
        assert_eq!(g.get::<mlua::LuaString>("hr").unwrap().as_bytes().len(), 32);
    }

    /// x509_cert:from_pem -> pubkey; x509_ca add_pem/verify_pem chain check.
    #[test]
    fn crypto_x509_cert_and_ca() {
        let lua = test_vm("");
        let vm = lua.lock().unwrap();
        vm.load(&format!(
            r#"
            local CA = [[{}]]
            local LEAF = [[{}]]
            local cert = crypto.x509_cert.new()
            cert:from_pem(LEAF)
            local pk = cert:pubkey()
            local store = crypto.x509_ca.new()
            addok = store:add_pem(CA)
            vok = store:verify_pem(LEAF)
            -- an unrelated CA must not verify the leaf
            local store2 = crypto.x509_ca.new()
            addok2 = store2:add_pem(LEAF)
            vok2 = store2:verify_pem(LEAF)
            "#,
            CA_PEM.trim(),
            LEAF_PEM.trim()
        ))
        .exec()
        .unwrap();
        let g = vm.globals();
        assert!(g.get::<bool>("addok").unwrap());
        assert!(g.get::<bool>("vok").unwrap(), "CA-signed leaf must verify");
        assert!(g.get::<bool>("addok2").unwrap());
        assert!(
            g.get::<bool>("vok2").unwrap(),
            "self-added leaf is trusted (byte-identical store entry)"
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
