//! U8: the Lua bridge (§3.5) - the ABI, and the `backend` module a script is written against.
//!
//! The engine's `DLWLuaBackend` turns each point of a connection's life into a call on a function in a
//! script, and the ABI is recorded call by call: `lua_getglobal(vm, method)`, then the script's `self`
//! as a light userdata and the data as a string, `lua_pcall(vm, 2, 2)` - two arguments, two returns -
//! an integer code and a string, then `lua_gc(vm, LUA_GCSTEP, 0)` once per call. The initialisation
//! sequence is recorded too: `luaL_newstate` → `luaL_openlibs` → the four modules → the global
//! `settings={user,password,method}` → load and run the script file.
//!
//! What is here is that: the VM, the sequence, the ABI, and the `backend` and `network` modules, with
//! the enumerations the scripts are written against. Two things are deliberately not:
//!
//! - **`crypto` and `http` are not registered.** The spec lists their function names (`pseudo_bytes`,
//!   `add`, `seed`, `load`, `write`, `key.generate`, `cert.verify_pem`…) without saying what any of them
//!   computes or returns. A module filled in by guesswork would run and mean something else, and a
//!   script that calls one here fails on a nil, which is the honest half of not having it.
//! - **The backend hooks are not wired.** The engine calls the script at eight points of a connection's
//!   life (`backendConnectWithHost:onPort:isConnect:`, `backendHandshake`, `backendReadData:state:`,
//!   `backendWriteData:`, `backendNextReadLength`, `backendTlsSettings`, `backendHasFailed`,
//!   `backendSupportsWithContext:`), and the *method names* it looks up are not recorded - so a `Lua`
//!   node cannot be built from them, and this file does not pretend otherwise. What it does is the ABI
//!   those calls are made through, which the tests drive from both sides.
//!
//! The detail that needed no permission to be faithful: the engine compares the returned string with
//! the data it passed in and **reuses the original buffer** when the two are byte-identical, rather than
//! copying. That is `Returned::Same` here, and it is what a caller checks before allocating.

use mlua::{LightUserData, Lua as Vm, Table, Value};
use std::ffi::c_void;

/// `ADDRESS{IPV4=1, INVALID=2, DOMAIN=3, IPV6=4}`.
pub mod address {
    pub const IPV4: i64 = 1;
    pub const INVALID: i64 = 2;
    pub const DOMAIN: i64 = 3;
    pub const IPV6: i64 = 4;
}

/// `PROXY{NONE=0, HTTP_PLAIN=1, HTTP_TUNNEL=2, SOCKS_TUNNEL=3, REWRITE_LOCAL=4, REWRITE_302=5,
/// REWRITE_REJECT=6, REWRITE_PROXY=7}`.
pub mod proxy {
    pub const NONE: i64 = 0;
    pub const HTTP_PLAIN: i64 = 1;
    pub const HTTP_TUNNEL: i64 = 2;
    pub const SOCKS_TUNNEL: i64 = 3;
    pub const REWRITE_LOCAL: i64 = 4;
    pub const REWRITE_302: i64 = 5;
    pub const REWRITE_REJECT: i64 = 6;
    pub const REWRITE_PROXY: i64 = 7;
}

/// `SUPPORT{NONE=0, TLS=1, DIRECT_WRITE=2, DIRECT_READ=4}`: the bits a script sets and the backend
/// reads back, which is how a script says "hand me the bytes myself".
pub mod support {
    pub const NONE: i64 = 0;
    pub const TLS: i64 = 1;
    pub const DIRECT_WRITE: i64 = 2;
    pub const DIRECT_READ: i64 = 4;
}

/// `RESULT{ERROR=-1, SUCCESS=0, IGNORE=1, CLOSE=2, HANDSHAKE=3, DIRECT=4}`: what the script's integer
/// return means at each hook.
pub mod result {
    pub const ERROR: i64 = -1;
    pub const SUCCESS: i64 = 0;
    pub const IGNORE: i64 = 1;
    pub const CLOSE: i64 = 2;
    pub const HANDSHAKE: i64 = 3;
    pub const DIRECT: i64 = 4;
}

/// What a script is told about the connection it is being asked about, and where its answers go.
///
/// The field names follow the `backend` module's readers one for one, because that module *is* this: the
/// engine hands the script a light userdata and the module's functions cast it back to the backend. The
/// same is true here - see `call` for the safety argument.
#[derive(Clone, Debug, Default, PartialEq, Eq)]
pub struct Context {
    /// `set_flags`/`get_flags`: the `SUPPORT` bits.
    pub flags: i64,
    /// `set_counter`/`get_counter`: the engine's per-connection counter.
    pub counter: i64,
    /// `get_uuid`.
    pub uuid: String,
    /// `get_proxy_type`: one of the `PROXY` values.
    pub proxy_type: i64,
    /// `get_address_type`: one of the `ADDRESS` values.
    pub address_type: i64,
    /// `get_address_host`: the destination as the client named it.
    pub address_host: String,
    /// `get_address_bytes`: the destination in the protocol's own encoding.
    pub address_bytes: Vec<u8>,
    /// `get_address_port`.
    pub address_port: u16,
    /// `get_method_bytes`: the cipher method.
    pub method: Vec<u8>,
    /// `get_password_bytes`.
    pub password: Vec<u8>,
    /// What `write` wrote, in order: the engine writes straight to the socket, and collecting it here is
    /// what lets a caller (or a test) see what a script produced.
    pub written: Vec<u8>,
    /// What `debug` said. The engine logs it; collecting it means the caller decides where it goes.
    pub logged: Vec<String>,
}

impl Context {
    /// A context for a name and port, with the address type that goes with them.
    pub fn naming(host: &str, port: u16, uuid: &str) -> Context {
        Context {
            flags: support::NONE,
            counter: 0,
            uuid: uuid.to_string(),
            proxy_type: proxy::NONE,
            address_type: address::DOMAIN,
            address_host: host.to_string(),
            address_bytes: Vec::new(),
            address_port: port,
            method: Vec::new(),
            password: Vec::new(),
            written: Vec::new(),
            logged: Vec::new(),
        }
    }
}

/// What the second return of a script call was.
#[derive(Clone, Debug, PartialEq, Eq)]
pub enum Returned {
    /// Byte-identical to the data that went in, so the engine reuses that buffer instead of copying it: a
    /// script that decides to leave the bytes alone costs nothing.
    Same,
    /// Different bytes, which the caller takes as its own.
    Changed(Vec<u8>),
}

/// What a call came back with: the integer code and the data.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Reply {
    pub code: i64,
    pub data: Returned,
}

/// A script, loaded and ready to be called.
pub struct Script {
    vm: Vm,
    path: String,
}

impl Script {
    /// `luaL_newstate` → `luaL_openlibs` → the modules → `settings` → load and run the file.
    ///
    /// `settings` is the global the engine injects before running the script, and it is how a script
    /// finds the node's credentials without being told them separately.
    pub fn load(path: &str, user: &str, password: &str, method: &str) -> Result<Script, String> {
        // `Vm::new` is `luaL_newstate` plus `luaL_openlibs`: mlua opens the standard libraries with the
        // state, which is the first two steps of the sequence.
        let vm = Vm::new();
        register(&vm)?;

        let settings = vm
            .create_table()
            .map_err(|e| format!("lua settings: {e}"))?;
        settings
            .set("user", user)
            .and_then(|()| settings.set("password", password))
            .and_then(|()| settings.set("method", method))
            .map_err(|e| format!("lua settings: {e}"))?;
        vm.globals()
            .set("settings", settings)
            .map_err(|e| format!("lua settings: {e}"))?;

        let source = std::fs::read_to_string(path).map_err(|e| format!("{path}: {e}"))?;
        vm.load(&source)
            .set_name(path)
            .exec()
            .map_err(|e| format!("{path}: {e}"))?;
        Ok(Script {
            vm,
            path: path.to_string(),
        })
    }

    /// The file this script came from, for errors and for a log line.
    pub fn path(&self) -> &str {
        &self.path
    }

    /// Whether the script defines a hook at all.
    ///
    /// Not every script defines every hook: the engine's `trojan-backend.lua` has no read or write hook,
    /// and a missing one there means the bytes pass through untouched. Asking first is how the caller
    /// gets that instead of an error naming a function the script never claimed to have.
    pub fn has(&self, method: &str) -> bool {
        matches!(
            self.vm.globals().get::<Value>(method),
            Ok(Value::Function(_))
        )
    }

    /// `backendExecuteMethod:context:data:code:`: look the method up, pass two arguments, take two back.
    ///
    /// The pointer in the light userdata is to `context`, borrowed for the length of this call and
    /// handed back the moment it returns. The safety argument is the engine's own: Lua runs on one
    /// thread, the call is synchronous, and a script that stashes the pointer somewhere and uses it
    /// later is doing something the engine's own module would not survive either. It is not made
    /// `'static` for exactly that reason - the alternative would be an `Rc<RefCell<..>>` the script could
    /// keep, which is a lifetime rule the engine does not have.
    pub fn call(
        &mut self,
        method: &str,
        context: &mut Context,
        data: &[u8],
    ) -> Result<Reply, String> {
        let value = self
            .vm
            .globals()
            .get::<Value>(method)
            .map_err(|e| format!("lua: {e}"))?;
        let function = match value {
            Value::Function(function) => function,
            _ => return Err(format!("the script has no function named {method:?}")),
        };
        let self_ptr = LightUserData(context as *mut Context as *mut c_void);
        let returned: mlua::MultiValue = function
            .call((
                self_ptr,
                self.vm.create_string(data).map_err(|e| e.to_string())?,
            ))
            .map_err(|e| format!("{method}: {e}"))?;

        // Two returns, read the way the engine reads them: the integer first, then the string, and the
        // stack is left as it was found. A hook that returns only the code (`wa_lua_on_flags_cb`,
        // `wa_lua_on_handshake_cb`, `wa_lua_on_close_cb` do) is not an error: the engine's own call is
        // `lua_pcall(.., 2, 2, ..)`, which pads the second slot with nil, and what nil means there is
        // "no data" - which is how it is read here.
        let mut returned = returned.into_iter();
        let code = match returned.next() {
            Some(Value::Integer(code)) => code,
            Some(Value::Number(code)) => code as i64,
            // A hook may answer in booleans where a method answers in `RESULT` codes: the shipped
            // `wa_lua_on_handshake_cb` returns `true`/`false`, and the scripts are the ground truth for
            // the contract. Read as 1/0 rather than refused.
            Some(Value::Boolean(value)) => i64::from(value),
            other => {
                return Err(format!(
                    "{method} returned {other:?} where a code was expected"
                ))
            }
        };
        let bytes = match returned.next() {
            Some(Value::String(text)) => text.as_bytes().to_vec(),
            Some(Value::Nil) | None => Vec::new(),
            other => {
                return Err(format!(
                    "{method} returned {other:?} where data was expected"
                ))
            }
        };
        // The engine's own comparison, and the reason this is a `Returned` rather than a `Vec`: a script
        // that hands the data straight back gets the buffer it was given.
        let data = if bytes == data {
            Returned::Same
        } else {
            Returned::Changed(bytes)
        };

        // `lua_gc(vm, LUA_GCSTEP, 0)`: one step of the incremental collector per call, which is how the
        // engine keeps a script's garbage from arriving in one pause.
        self.vm.gc_step().map_err(|e| format!("lua gc: {e}"))?;
        Ok(Reply { code, data })
    }
}

/// Register the modules, the way the engine's own factory does.
///
/// `analysis/FORMATS_RECOVERED.md` §9 has the address of that factory: `sub_1000AF358` calls
/// `luaL_requiref(L, name, openf, 1)` once per module, and that last argument is `glb = 1` - it sets the
/// **global** *and* leaves the module in `package.loaded`. Setting only the global is what this used to
/// do, and the consequence was invisible until a real script was loaded: every script in the appex
/// opens with `local backend = require 'backend'`, so `require` returned nil and the script died on its
/// first line. The shipped scripts are the ground truth for this contract, which is how the bug was
/// found - see the tests that load them out of the appex when it is present.
fn register(vm: &Vm) -> Result<(), String> {
    let backend = vm.create_table().map_err(|e| e.to_string())?;
    module(&backend, backend_functions(vm)?).map_err(|e| e.to_string())?;
    table(
        vm,
        &backend,
        "ADDRESS",
        &[
            ("IPV4", address::IPV4),
            ("INVALID", address::INVALID),
            ("DOMAIN", address::DOMAIN),
            ("IPV6", address::IPV6),
        ],
    )?;
    table(
        vm,
        &backend,
        "PROXY",
        &[
            ("NONE", proxy::NONE),
            ("HTTP_PLAIN", proxy::HTTP_PLAIN),
            ("HTTP_TUNNEL", proxy::HTTP_TUNNEL),
            ("SOCKS_TUNNEL", proxy::SOCKS_TUNNEL),
            ("REWRITE_LOCAL", proxy::REWRITE_LOCAL),
            ("REWRITE_302", proxy::REWRITE_302),
            ("REWRITE_REJECT", proxy::REWRITE_REJECT),
            ("REWRITE_PROXY", proxy::REWRITE_PROXY),
        ],
    )?;
    table(
        vm,
        &backend,
        "SUPPORT",
        &[
            ("NONE", support::NONE),
            ("TLS", support::TLS),
            ("DIRECT_WRITE", support::DIRECT_WRITE),
            ("DIRECT_READ", support::DIRECT_READ),
        ],
    )?;
    table(
        vm,
        &backend,
        "RESULT",
        &[
            ("ERROR", result::ERROR),
            ("SUCCESS", result::SUCCESS),
            ("IGNORE", result::IGNORE),
            ("CLOSE", result::CLOSE),
            ("HANDSHAKE", result::HANDSHAKE),
            ("DIRECT", result::DIRECT),
        ],
    )?;
    requiref(vm, "backend", &backend)?;

    let network = vm.create_table().map_err(|e| e.to_string())?;
    module(&network, network_functions(vm)?).map_err(|e| e.to_string())?;
    requiref(vm, "network", &network)?;

    // `http`: one function, and both shipped scripts `require` it. §9 read it out of the binary: it
    // answers "is this line an HTTP/1.x request line" and nothing else, so there is no request builder
    // here to get wrong.
    let http = vm.create_table().map_err(|e| e.to_string())?;
    module(&http, http_functions(vm)?).map_err(|e| e.to_string())?;
    requiref(vm, "http", &http)?;

    // `crypto`: what the scripts reach for, which §9 identified as a LuaCrypto 0.3.1 binding. Only the
    // digest half is here - see the module note for what is deliberately not.
    let crypto = vm.create_table().map_err(|e| e.to_string())?;
    // `crypto.digest` is a *table* of functions, not a function: the script says
    // `crypto.digest.new(...)`, so a function here would be indexed and refused.
    let digest = vm.create_table().map_err(|e| e.to_string())?;
    crypto_functions(vm, &digest)?;
    crypto.set("digest", digest).map_err(|e| e.to_string())?;
    requiref(vm, "crypto", &crypto)?;
    Ok(())
}

/// `luaL_requiref(L, name, openf, 1)`: the module goes into `package.loaded` **and** into the globals.
///
/// Both halves matter, and for different callers: `require` is how a script written for this engine asks
/// for its modules, and the global is what a script that just says `backend.get_uuid` gets.
fn requiref(vm: &Vm, name: &str, module: &Table) -> Result<(), String> {
    let package = vm
        .globals()
        .get::<Table>("package")
        .map_err(|e| format!("lua package: {e}"))?;
    let loaded = package
        .get::<Table>("loaded")
        .map_err(|e| format!("lua package.loaded: {e}"))?;
    loaded
        .set(name, module)
        .map_err(|e| format!("lua package.loaded.{name}: {e}"))?;
    vm.globals()
        .set(name, module)
        .map_err(|e| format!("lua {name}: {e}"))
}

fn table(vm: &Vm, into: &Table, name: &str, values: &[(&str, i64)]) -> Result<(), String> {
    let names = vm.create_table().map_err(|e| e.to_string())?;
    for (key, value) in values {
        names.set(*key, *value).map_err(|e| e.to_string())?;
    }
    into.set(name, names).map_err(|e| e.to_string())
}

fn module(into: &Table, functions: Vec<(&'static str, mlua::Function)>) -> Result<(), String> {
    for (name, function) in functions {
        into.set(name, function).map_err(|e| e.to_string())?;
    }
    Ok(())
}

/// The pointer a module function is handed, borrowed for the length of the call.
///
/// # Safety
///
/// The pointer comes from `Script::call`, which holds the `&mut Context` for the whole call: everything a
/// module function can do happens inside it, on one thread, before it returns. Nothing here stores the
/// pointer past the call.
fn context<'a>(self_ptr: &LightUserData) -> &'a mut Context {
    unsafe { &mut *(self_ptr.0 as *mut Context) }
}

/// The `backend` module: the thirteen functions §3.5 lists, in its order.
fn backend_functions(vm: &Vm) -> Result<Vec<(&'static str, mlua::Function)>, String> {
    let error = |e: mlua::Error| e.to_string();
    Ok(vec![
        (
            "set_flags",
            vm.create_function(|_, (self_ptr, flags): (LightUserData, i64)| {
                context(&self_ptr).flags = flags;
                Ok(())
            })
            .map_err(error)?,
        ),
        (
            "get_flags",
            vm.create_function(|_, self_ptr: LightUserData| Ok(context(&self_ptr).flags))
                .map_err(error)?,
        ),
        (
            "set_counter",
            vm.create_function(|_, (self_ptr, value): (LightUserData, i64)| {
                context(&self_ptr).counter = value;
                Ok(())
            })
            .map_err(error)?,
        ),
        (
            "get_counter",
            vm.create_function(|_, self_ptr: LightUserData| Ok(context(&self_ptr).counter))
                .map_err(error)?,
        ),
        (
            "get_uuid",
            vm.create_function(|_, self_ptr: LightUserData| Ok(context(&self_ptr).uuid.clone()))
                .map_err(error)?,
        ),
        (
            "get_proxy_type",
            vm.create_function(|_, self_ptr: LightUserData| Ok(context(&self_ptr).proxy_type))
                .map_err(error)?,
        ),
        (
            "get_address_type",
            vm.create_function(|_, self_ptr: LightUserData| Ok(context(&self_ptr).address_type))
                .map_err(error)?,
        ),
        (
            "get_address_host",
            vm.create_function(|_, self_ptr: LightUserData| {
                Ok(context(&self_ptr).address_host.clone())
            })
            .map_err(error)?,
        ),
        (
            "get_address_bytes",
            vm.create_function(|lua, self_ptr: LightUserData| {
                lua.create_string(&context(&self_ptr).address_bytes)
            })
            .map_err(error)?,
        ),
        (
            "get_address_port",
            vm.create_function(|_, self_ptr: LightUserData| {
                Ok(context(&self_ptr).address_port as i64)
            })
            .map_err(error)?,
        ),
        (
            "get_method_bytes",
            vm.create_function(|lua, self_ptr: LightUserData| {
                lua.create_string(&context(&self_ptr).method)
            })
            .map_err(error)?,
        ),
        (
            "get_password_bytes",
            vm.create_function(|lua, self_ptr: LightUserData| {
                lua.create_string(&context(&self_ptr).password)
            })
            .map_err(error)?,
        ),
        (
            "write",
            vm.create_function(|_, (self_ptr, data): (LightUserData, mlua::LuaString)| {
                context(&self_ptr)
                    .written
                    .extend_from_slice(&data.as_bytes());
                Ok(())
            })
            .map_err(error)?,
        ),
        (
            // Nothing to release here, and saying so is better than a function that pretends: the engine
            // frees a buffer that only exists because its data came out of C, and a script's strings are
            // Lua's own.
            "free",
            vm.create_function(|_, _: Value| Ok(())).map_err(error)?,
        ),
        (
            "debug",
            vm.create_function(|_, (first, second): (Value, Option<String>)| {
                match (first, second) {
                    // `backend.debug(ctx, text)`, the shape the module's other functions take.
                    (Value::LightUserData(pointer), Some(text)) => {
                        context(&pointer).logged.push(text)
                    }
                    // `backend.debug(text)`: both shipped scripts log this way, without naming the
                    // context - so there is nothing per-connection to attach it to, and it goes to the
                    // process's own log, which is where a diagnostic belongs when the script did not
                    // say which connection it was about.
                    (Value::String(text), _) => {
                        crate::log::info(format!(
                            "[lua] {}",
                            String::from_utf8_lossy(&text.as_bytes())
                        ));
                    }
                    (other, _) => {
                        return Err(mlua::Error::RuntimeError(format!(
                            "backend.debug was given {other:?}"
                        )))
                    }
                }
                Ok(())
            })
            .map_err(error)?,
        ),
    ])
}

/// The `network` module: the four byte-order helpers §3.5 lists.
///
/// `htons`/`htonl` return a **two- or four-byte string**, not a number, and the author's own
/// `trojan-backend.lua` is the evidence: it builds its head by concatenation (`res .. htons(port) ..`),
/// and a number there would be appended as its decimal digits - which is exactly what happened before
/// this was fixed, turning port 443 into the five bytes `"47873"`. `ntohs`/`ntohl` go the other way: a
/// wire value in, an integer out. A number is still accepted by the `n` forms, because "read a number off
/// the wire and swap it" is the same operation.
fn network_functions(vm: &Vm) -> Result<Vec<(&'static str, mlua::Function)>, String> {
    let error = |e: mlua::Error| e.to_string();
    Ok(vec![
        (
            "htons",
            vm.create_function(|vm, value: i64| vm.create_string((value as u16).to_be_bytes()))
                .map_err(error)?,
        ),
        (
            "htonl",
            vm.create_function(|vm, value: i64| vm.create_string((value as u32).to_be_bytes()))
                .map_err(error)?,
        ),
        (
            "ntohs",
            vm.create_function(|_, value: Value| Ok(from_wire(&value, 2)))
                .map_err(error)?,
        ),
        (
            "ntohl",
            vm.create_function(|_, value: Value| Ok(from_wire(&value, 4)))
                .map_err(error)?,
        ),
    ])
}

/// A big-endian integer read off the wire: `width` bytes from a string, or the byte-swapped value of a
/// number. Shorter input than `width` is taken as zero-extended rather than refused, because a script
/// that passes the wrong width has a bug it will see immediately.
fn from_wire(value: &Value, width: usize) -> i64 {
    // The two input shapes mean different things, and only one of them is a swap: a *string* is already
    // in network order, so reading it big-endian is the whole operation (`ntohs("\x00\x50")` is 80); a
    // *number* is a host value someone wants swapped (`ntohs(0x0050)` is 0x5000). Treating them the same
    // way round would collapse a round trip into a no-op. Short input is zero-extended rather than
    // refused: a script passing the wrong width has a bug it will see immediately.
    let mut bytes = [0u8; 4];
    let number = match value {
        Value::String(text) => {
            for (index, byte) in text.as_bytes().iter().take(width).enumerate() {
                bytes[index] = *byte;
            }
            let raw = u32::from_be_bytes(bytes);
            // Read at the field's own width: a two-byte value sitting in the *high* half of a u32 is not
            // the number those two bytes mean.
            return match width {
                2 => u16::from_be_bytes([bytes[0], bytes[1]]) as i64,
                _ => raw as i64,
            };
        }
        Value::Integer(value) => *value as u32,
        Value::Number(value) => *value as u32,
        _ => 0,
    };
    match width {
        2 => ((number as u16).to_be()) as i64,
        _ => (number.to_be()) as i64,
    }
}

/// `http`: the seven methods §9 read out of the binary, and the check it makes around them.
///
/// The method strings carry their trailing space in the binary (`"GET "`, `"POST "`, ...), which is why
/// they are written that way here: matching `"GET"` and then looking for a space would also accept
/// `"GETTING"`. After the method it requires a request target, whitespace, and `HTTP/1.0` or `HTTP/1.1`
/// followed by CRLF - so this answers exactly one question and does not look at the body.
const HTTP_METHODS: [&str; 7] = [
    "GET ", "POST ", "HEAD ", "OPTIONS ", "TRACE ", "PUT ", "DELETE ",
];

/// Whether `line` is an HTTP/1.x request line, the way the engine's `is_http_request` decides it.
pub fn is_http_request(line: &[u8]) -> bool {
    let Some(method) = HTTP_METHODS
        .iter()
        .find(|method| line.starts_with(method.as_bytes()))
    else {
        return false;
    };
    let mut at = method.len();
    // The request target: at least one byte that is not a space.
    let target = at;
    while at < line.len() && line[at] != b' ' {
        at += 1;
    }
    if at == target || at == line.len() {
        return false;
    }
    // Whitespace, then the version and the CRLF that ends the line.
    while at < line.len() && line[at] == b' ' {
        at += 1;
    }
    let rest = &line[at..];
    rest.starts_with(b"HTTP/1.0\r\n") || rest.starts_with(b"HTTP/1.1\r\n")
}

fn http_functions(vm: &Vm) -> Result<Vec<(&'static str, mlua::Function)>, String> {
    let error = |e: mlua::Error| e.to_string();
    Ok(vec![(
        "is_http_request",
        vm.create_function(|_, text: mlua::LuaString| Ok(is_http_request(&text.as_bytes())))
            .map_err(error)?,
    )])
}

/// The digest half of LuaCrypto, which is the half the shipped scripts use.
///
/// `trojan-backend.lua` builds its head from `crypto.digest.new('SHA224')`; nothing in the appex reaches
/// for the rest of LuaCrypto (encrypt/decrypt/sign/verify/hmac/pkey/x509/rand), and those would mean
/// carrying an OpenSSL-shaped surface - the same trade this project already declined for REALITY. What
/// is here is `digest.new(name)` returning an object with `update` and `final`, which is the shape the
/// script uses; `final` returns the raw digest, which is what LuaCrypto documents.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Digest {
    Md5,
    Sha1,
    Sha224,
    Sha256,
    Sha512,
}

impl Digest {
    pub fn by_name(name: &str) -> Option<Digest> {
        match name.trim().to_ascii_uppercase().replace('-', "").as_str() {
            "MD5" => Some(Digest::Md5),
            "SHA1" => Some(Digest::Sha1),
            "SHA224" => Some(Digest::Sha224),
            "SHA256" => Some(Digest::Sha256),
            "SHA512" => Some(Digest::Sha512),
            _ => None,
        }
    }

    pub fn hasher(self) -> Hasher {
        // One import covers all five: every RustCrypto hash here implements the same `Digest` trait,
        // which is where `new` comes from.
        use sha2::Digest as _;
        match self {
            Digest::Md5 => Hasher::Md5(md5::Md5::new()),
            Digest::Sha1 => Hasher::Sha1(sha1::Sha1::new()),
            Digest::Sha224 => Hasher::Sha224(sha2::Sha224::new()),
            Digest::Sha256 => Hasher::Sha256(sha2::Sha256::new()),
            Digest::Sha512 => Hasher::Sha512(sha2::Sha512::new()),
        }
    }

    pub fn name(self) -> &'static str {
        match self {
            Digest::Md5 => "MD5",
            Digest::Sha1 => "SHA1",
            Digest::Sha224 => "SHA224",
            Digest::Sha256 => "SHA256",
            Digest::Sha512 => "SHA512",
        }
    }
}

/// A digest in progress. The five the scripts could name, and the crates this tree already has them in.
pub enum Hasher {
    Md5(md5::Md5),
    Sha1(sha1::Sha1),
    Sha224(sha2::Sha224),
    Sha256(sha2::Sha256),
    Sha512(sha2::Sha512),
}

impl Hasher {
    pub fn update(&mut self, data: &[u8]) {
        use sha2::Digest as _;
        match self {
            Hasher::Md5(hasher) => hasher.update(data),
            Hasher::Sha1(hasher) => hasher.update(data),
            Hasher::Sha224(hasher) => hasher.update(data),
            Hasher::Sha256(hasher) => hasher.update(data),
            Hasher::Sha512(hasher) => hasher.update(data),
        }
    }

    /// Consume the digest, which is what `final` does in LuaCrypto: the object afterwards is spent.
    pub fn finalize(self) -> Vec<u8> {
        use sha2::Digest as _;
        match self {
            Hasher::Md5(hasher) => hasher.finalize().to_vec(),
            Hasher::Sha1(hasher) => hasher.finalize().to_vec(),
            Hasher::Sha224(hasher) => hasher.finalize().to_vec(),
            Hasher::Sha256(hasher) => hasher.finalize().to_vec(),
            Hasher::Sha512(hasher) => hasher.finalize().to_vec(),
        }
    }
}

/// The members of `crypto.digest`, set on the table `crypto.digest` will be.
fn crypto_functions(vm: &Vm, digest: &Table) -> Result<(), String> {
    let error = |e: mlua::Error| e.to_string();
    let list = vm
        .create_function(|vm, ()| {
            let names = vm.create_table()?;
            for (index, digest) in [
                Digest::Md5,
                Digest::Sha1,
                Digest::Sha224,
                Digest::Sha256,
                Digest::Sha512,
            ]
            .iter()
            .enumerate()
            {
                names.set(index + 1, digest.name())?;
            }
            Ok(names)
        })
        .map_err(error)?;

    let new_digest = vm
        .create_function(|vm, name: String| {
            let digest = Digest::by_name(&name)
                .ok_or_else(|| mlua::Error::RuntimeError(format!("no digest named {name:?}")))?;
            // `crypto.digest.new` hands back an *object* with methods, and the script keeps it across
            // calls (`sha224:update(..)` then `sha224:final()`), so the state lives behind a mutex the
            // closures share rather than in a Lua value.
            let state = std::sync::Arc::new(std::sync::Mutex::new(Some(digest.hasher())));
            let object = vm.create_table()?;
            let updater = std::sync::Arc::clone(&state);
            object.set(
                "update",
                vm.create_function(move |_, (_this, data): (mlua::Value, mlua::LuaString)| {
                    let mut held = updater.lock().expect("the digest");
                    let hasher = held.as_mut().ok_or_else(|| {
                        mlua::Error::RuntimeError("final() was already called".into())
                    })?;
                    hasher.update(&data.as_bytes());
                    Ok(())
                })?,
            )?;
            let finisher = std::sync::Arc::clone(&state);
            object.set(
                "final",
                vm.create_function(move |vm, _this: mlua::Value| {
                    let mut held = finisher.lock().expect("the digest");
                    let hasher = held.take().ok_or_else(|| {
                        mlua::Error::RuntimeError("final() was already called".into())
                    })?;
                    vm.create_string(hasher.finalize())
                })?,
            )?;
            Ok(object)
        })
        .map_err(error)?;

    digest.set("new", new_digest).map_err(error)?;
    digest.set("list", list).map_err(error)?;
    Ok(())
}

#[cfg(test)]
mod tests {
    use super::*;

    /// The appex that ships the author's own scripts. It is a vendor artifact rather than part of this
    /// tree, so a test that needs it says so and returns instead of failing: what it is for is running a
    /// script *nobody here wrote*, which is the only way to check this layer's contract.
    const APPEX: &str = concat!(
        env!("CARGO_MANIFEST_DIR"),
        "/../../unpacked/Payload/Shadowrocket.app/PlugIns/PacketTunnel.appex"
    );

    fn appex_script(name: &str) -> Option<String> {
        let path = format!("{APPEX}/{name}");
        std::path::Path::new(&path).exists().then_some(path)
    }

    /// `is_http_request` and nothing else: the seven methods the binary carries (with their trailing
    /// spaces), a request target, whitespace, and `HTTP/1.0`/`HTTP/1.1` plus CRLF.
    #[test]
    fn the_http_module_only_answers_whether_a_line_is_a_request() {
        for method in ["GET", "POST", "HEAD", "OPTIONS", "TRACE", "PUT", "DELETE"] {
            let line = format!("{method} /index.html HTTP/1.1\r\n");
            assert!(is_http_request(line.as_bytes()), "{method}");
        }
        assert!(is_http_request(b"GET / HTTP/1.0\r\n"));
        for bad in [
            &b"GETTING / HTTP/1.1\r\n"[..], // the method strings carry their space
            b"connect example.com:443 HTTP/1.1\r\n",
            b"GET / HTTP/2\r\n",
            b"GET /HTTP/1.1\r\n", // no whitespace after the target
            b"GET  HTTP/1.1\r\n", // no target at all
            b"GET / HTTP/1.1\n",  // not CRLF
            b"",
        ] {
            assert!(!is_http_request(bad), "{:?}", String::from_utf8_lossy(bad));
        }
    }

    /// The `crypto` module, against a published vector rather than against itself: FIPS 180-4's
    /// SHA-224 of `abc`. It goes through the same path a script uses - `crypto.digest.new`, `update`,
    /// `final` - because the point is the binding, not the hash.
    #[test]
    fn the_crypto_module_hashes_through_the_path_a_script_uses() {
        let path = script(
            "crypto",
            "local digest = crypto.digest\n\
             local d = digest.new('SHA224')\n\
             d:update('a')\n\
             d:update('bc')\n\
             local sum = d:final()\n\
             function wa_lua_check(ctx, buf)\n\
               return 0, sum\n\
             end\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.com", 443, "u");
        let reply = script
            .call("wa_lua_check", &mut context, b"")
            .expect("call");
        let got: String = match reply.data {
            Returned::Changed(bytes) => bytes.iter().map(|b| format!("{b:02x}")).collect(),
            Returned::Same => panic!("the script returned the input it was given"),
        };
        assert_eq!(
            got,
            "23097d223405d8228642a477bda255b32aadbce4bda0b3f7e36c9da7"
        );
    }

    /// The engine's own `trojan-backend.lua`, loaded and driven hook by hook.
    ///
    /// This is the contract test the layer did not have, and it is the reason `require` had to be fixed:
    /// the script opens with `require 'backend'`, `require 'network'` and `require 'http'`, and uses
    /// `crypto` as a global. The head it writes is asserted byte for byte, with the hash taken from the
    /// same published vector as above.
    #[test]
    fn the_author_s_trojan_script_writes_the_head_it_is_supposed_to() {
        let Some(path) = appex_script("trojan-backend.lua") else {
            return;
        };
        let mut script = Script::load(&path, "user", "abc", "sha224").expect("the script loads");
        let mut context = Context::naming("example.com", 443, "a-uuid");

        // `wa_lua_on_flags_cb` returns 0x01, which is SUPPORT.TLS: this script expects the transport to
        // be TLS, and the caller is what has to provide it.
        let flags = script
            .call("wa_lua_on_flags_cb", &mut context, b"")
            .expect("flags");
        assert_eq!(flags.code, support::TLS);

        // And the head: the digest, the marker, the address type, the name, the port, the marker.
        let done = script
            .call("wa_lua_on_handshake_cb", &mut context, b"")
            .expect("handshake");
        assert_eq!(done.code, 1, "true: the head is the whole handshake");
        let mut expected = Vec::new();
        expected.extend_from_slice(&[
            0x23, 0x09, 0x7d, 0x22, 0x34, 0x05, 0xd8, 0x22, 0x86, 0x42, 0xa4, 0x77, 0xbd, 0xa2,
            0x55, 0xb3, 0x2a, 0xad, 0xbc, 0xe4, 0xbd, 0xa0, 0xb3, 0xf7, 0xe3, 0x6c, 0x9d, 0xa7,
        ]);
        expected.extend_from_slice(&[0x0d, 0x0a, 0x01, address::DOMAIN as u8]);
        expected.push(11);
        expected.extend_from_slice(b"example.com");
        expected.extend_from_slice(&[0x01, 0xbb]);
        expected.extend_from_slice(&[0x0d, 0x0a]);
        assert_eq!(context.written, expected);

        // A close hook exists and frees the context, which is the fifth hook the scripts define.
        let closed = script
            .call("wa_lua_on_close_cb", &mut context, b"")
            .expect("close");
        assert_eq!(closed.code, result::SUCCESS);
    }

    /// The other shipped script, which is the one that exercises the read side: it writes a CONNECT, eats
    /// the response header, and then says what to do with everything after it.
    #[test]
    fn the_author_s_http_script_drives_a_connect_and_then_passes_bytes_through() {
        let Some(path) = appex_script("http-backend.lua") else {
            return;
        };
        let mut script = Script::load(&path, "", "", "").expect("the script loads");
        let mut context = Context::naming("example.com", 443, "a-uuid");

        let done = script
            .call("wa_lua_on_handshake_cb", &mut context, b"")
            .expect("handshake");
        assert_eq!(done.code, 0, "false: the response has not arrived yet");
        assert_eq!(
            context.written,
            b"CONNECT example.com:443 HTTP/1.1\r\nHost: example.com:443\r\nProxy-Connection: \
              Keep-Alive\r\n\r\n"
        );

        // The response header arrives: the script consumes it and says the handshake is still going.
        let header = script
            .call(
                "wa_lua_on_read_cb",
                &mut context,
                b"HTTP/1.1 200 Connection established\r\n\r\n",
            )
            .expect("read");
        assert_eq!(header.code, result::HANDSHAKE);
        let done = script
            .call("wa_lua_on_handshake_cb", &mut context, b"")
            .expect("handshake again");
        assert_eq!(done.code, 1, "true, now that the header has been seen");

        // After that the bytes are the caller's: `DIRECT` and the buffer it was handed.
        let body = script
            .call("wa_lua_on_read_cb", &mut context, b"a body")
            .expect("read");
        assert_eq!(body.code, result::DIRECT);
        assert_eq!(
            body.data,
            Returned::Same,
            "the script passes it straight back"
        );
        let written = script
            .call("wa_lua_on_write_cb", &mut context, b"request bytes")
            .expect("write");
        assert_eq!(written.code, result::DIRECT);
        assert_eq!(written.data, Returned::Same);
    }

    /// Write a script to a temp file, so the loader is exercised rather than the parser.
    fn script(name: &str, body: &str) -> String {
        let path =
            std::env::temp_dir().join(format!("shadowcore-lua-{}-{name}.lua", std::process::id()));
        std::fs::write(&path, body).expect("write the script");
        path.to_string_lossy().into_owned()
    }

    /// The ABI: two arguments in, two returns out, and the code is the integer.
    #[test]
    fn a_call_passes_two_arguments_and_takes_two_back() {
        let path = script(
            "abi",
            "function ask(self, data)\n  return backend.RESULT.SUCCESS, data .. '!'\nend\n",
        );
        let mut loaded = Script::load(&path, "u", "p", "aes-256-gcm").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-1");
        let reply = loaded.call("ask", &mut context, b"hi").expect("call");
        assert_eq!(reply.code, result::SUCCESS);
        assert_eq!(reply.data, Returned::Changed(b"hi!".to_vec()));
    }

    /// A script that hands the data straight back gets the buffer it was given: the engine compares and
    /// reuses rather than copying, and that is what `Returned::Same` means.
    #[test]
    fn handing_the_data_back_unchanged_is_the_reused_buffer() {
        let path = script(
            "same",
            "function pass(self, data)\n  return backend.RESULT.IGNORE, data\nend\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 80, "uid-2");
        let reply = script
            .call("pass", &mut context, b"the same bytes")
            .expect("call");
        assert_eq!(reply.code, result::IGNORE);
        assert_eq!(reply.data, Returned::Same);
    }

    /// The global the engine injects before running the script is there, with the node's credentials.
    #[test]
    fn settings_are_injected_before_the_script_runs() {
        let path = script(
            "settings",
            "function who(self, data)\n  return backend.RESULT.SUCCESS, settings.user .. '/' .. settings.method\nend\n",
        );
        let mut script =
            Script::load(&path, "alice", "secret", "chacha20-ietf-poly1305").expect("load");
        let mut context = Context::naming("example.test", 1, "uid-3");
        let reply = script.call("who", &mut context, b"").expect("call");
        assert_eq!(
            reply.data,
            Returned::Changed(b"alice/chacha20-ietf-poly1305".to_vec())
        );
    }

    /// The `backend` module reads the connection out of the light userdata, which is what the engine's
    /// `self` argument is for.
    #[test]
    fn the_backend_module_reads_the_context() {
        let path = script(
            "context",
            "function inspect(self, data)\n\
               local parts = {\n\
                 backend.get_address_host(self),\n\
                 tostring(backend.get_address_port(self)),\n\
                 tostring(backend.get_address_type(self)),\n\
                 backend.get_uuid(self),\n\
               }\n\
               backend.set_flags(self, backend.SUPPORT.TLS | backend.SUPPORT.DIRECT_READ)\n\
               backend.set_counter(self, 7)\n\
               backend.debug(self, 'inspected ' .. parts[1])\n\
               local bytes = backend.get_address_bytes(self)\n\
               backend.write(self, data .. bytes)\n\
               return backend.RESULT.HANDSHAKE, table.concat(parts, ':')\n\
             end\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("proxy.example", 8443, "uid-4");
        context.address_bytes = vec![3, b'w', b'w', b'w'];
        let reply = script.call("inspect", &mut context, b"Q").expect("call");

        assert_eq!(reply.code, result::HANDSHAKE);
        assert_eq!(
            reply.data,
            Returned::Changed(b"proxy.example:8443:3:uid-4".to_vec())
        );
        assert_eq!(
            context.flags,
            support::TLS | support::DIRECT_READ,
            "flags the script set are read back"
        );
        assert_eq!(context.counter, 7);
        assert_eq!(context.logged, vec!["inspected proxy.example".to_string()]);
        assert_eq!(
            context.written,
            b"Q\x03www".to_vec(),
            "what the script wrote, in order"
        );
    }

    /// The enumerations are the script's to use, with the values the spec records.
    #[test]
    fn the_enumerations_are_there_with_the_recorded_values() {
        let path = script(
            "enums",
            "function check(self, data)\n\
               assert(backend.ADDRESS.IPV4 == 1 and backend.ADDRESS.INVALID == 2)\n\
               assert(backend.ADDRESS.DOMAIN == 3 and backend.ADDRESS.IPV6 == 4)\n\
               assert(backend.PROXY.NONE == 0 and backend.PROXY.REWRITE_PROXY == 7)\n\
               assert(backend.SUPPORT.DIRECT_READ == 4)\n\
               assert(backend.RESULT.ERROR == -1 and backend.RESULT.DIRECT == 4)\n\
               return backend.RESULT.SUCCESS, 'ok'\n\
             end\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-5");
        let reply = script.call("check", &mut context, b"").expect("call");
        assert_eq!(reply.code, result::SUCCESS);
        assert_eq!(reply.data, Returned::Changed(b"ok".to_vec()));
    }

    /// `network`'s four helpers are byte order and nothing else.
    #[test]
    fn the_network_module_swaps_bytes_the_way_it_says() {
        let path = script(
            "network",
            "function order(self, data)\n\
               local n = network.htons(80)\n\
               local l = network.htonl(16909060)\n\
               local back = network.ntohs(n)\n\
               local same = (n == string.char(0x00, 0x50)) and 'yes' or 'no'\n\
               return backend.RESULT.SUCCESS,\n\
                 string.format('%d %d %d %d %s', #n, #l, back, network.ntohl(l), same)\n\
             end\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-6");
        let reply = script.call("order", &mut context, b"").expect("call");
        // `htons`/`htonl` hand back *bytes* - two and four of them - because that is what a script can
        // concatenate into a head, which is how `trojan-backend.lua` uses them. `ntohs`/`ntohl` are the
        // other direction: a wire value in, the integer out, so 80 goes out as 00 50 and comes back as
        // 80. This test asserted numbers in both directions until the author's script settled it.
        assert_eq!(
            reply.data,
            Returned::Changed(b"2 4 80 16909060 yes".to_vec())
        );
    }

    /// A method the script does not have is an error, which is what the engine reports rather than
    /// calling nothing.
    #[test]
    fn a_missing_method_is_an_error() {
        let path = script(
            "missing",
            "function present(self, data) return 0, data end\n",
        );
        let mut first = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-7");
        let e = first
            .call("absent", &mut context, b"")
            .expect_err("no such function");
        assert!(e.contains("absent"), "got: {e}");

        // And a name that is not a function at all is the same kind of error.
        let path = script("notafunction", "greeting = 'hello'\n");
        let mut second = Script::load(&path, "u", "p", "m").expect("load");
        let e = second
            .call("greeting", &mut context, b"")
            .expect_err("not a function");
        assert!(e.contains("greeting"), "got: {e}");
    }

    /// A script that asks for one of the modules this kernel does not register fails loudly on a nil,
    /// which is the honest half of not having it.
    #[test]
    fn the_half_of_crypto_that_is_not_here_fails_loudly() {
        // LuaCrypto also carries encrypt/decrypt/sign/verify/hmac/pkey/x509 over OpenSSL, and this tree
        // does not: the digest half is what the shipped scripts use. The point of this test is that the
        // absent half fails where it is called instead of looking like it worked.
        let path = script(
            "nocrpyto",
            "function use(self, data)\n  return 0, crypto.pkey(data)\nend\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-8");
        let e = script
            .call("use", &mut context, b"x")
            .expect_err("crypto.pkey is not registered");
        assert!(e.contains("pkey"), "got: {e}");
    }

    /// A script that does not compile is refused at load, with the file named.
    #[test]
    fn a_broken_script_is_refused_when_it_is_loaded() {
        let path = script("broken", "function half(self, data)\n  return 1,\n");
        let e = Script::load(&path, "u", "p", "m")
            .err()
            .expect("a syntax error");
        assert!(e.contains(&path), "the file is named: {e}");
    }

    /// A script that throws is an error naming the method, rather than a silent zero.
    #[test]
    fn a_throwing_script_is_an_error() {
        let path = script(
            "throws",
            "function boom(self, data)\n  error('no thank you')\nend\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-9");
        let e = script
            .call("boom", &mut context, b"")
            .expect_err("it threw");
        assert!(e.contains("boom") && e.contains("no thank you"), "got: {e}");
    }

    /// A script is a script: the returned code can be any integer, including the error one, and it is
    /// the script's word rather than something read out of the request.
    #[test]
    fn the_code_is_whatever_the_script_returns() {
        let path = script(
            "codes",
            "function fail(self, data)\n  return backend.RESULT.ERROR, data\nend\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-10");
        let reply = script.call("fail", &mut context, b"kept").expect("call");
        assert_eq!(reply.code, result::ERROR);
        assert_eq!(reply.data, Returned::Same, "the bytes were not touched");
    }
}
