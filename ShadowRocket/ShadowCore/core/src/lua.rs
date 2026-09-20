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
        // stack is left as it was found.
        let mut returned = returned.into_iter();
        let code = match returned.next() {
            Some(Value::Integer(code)) => code,
            Some(Value::Number(code)) => code as i64,
            other => {
                return Err(format!(
                    "{method} returned {other:?} where a code was expected"
                ))
            }
        };
        let bytes = match returned.next() {
            Some(Value::String(text)) => text.as_bytes().to_vec(),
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

/// Register the two modules this kernel can register honestly, with the enumerations beside them.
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
    vm.globals()
        .set("backend", backend)
        .map_err(|e| e.to_string())?;

    let network = vm.create_table().map_err(|e| e.to_string())?;
    module(&network, network_functions(vm)?).map_err(|e| e.to_string())?;
    vm.globals()
        .set("network", network)
        .map_err(|e| e.to_string())?;
    Ok(())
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
            vm.create_function(|_, (self_ptr, text): (LightUserData, String)| {
                context(&self_ptr).logged.push(text);
                Ok(())
            })
            .map_err(error)?,
        ),
    ])
}

/// The `network` module: the four byte-order helpers §3.5 lists, which are unambiguous.
fn network_functions(vm: &Vm) -> Result<Vec<(&'static str, mlua::Function)>, String> {
    let error = |e: mlua::Error| e.to_string();
    Ok(vec![
        (
            "htons",
            vm.create_function(|_, value: i64| Ok(((value as u16).to_be() as i64) & 0xffff))
                .map_err(error)?,
        ),
        (
            "htonl",
            vm.create_function(|_, value: i64| Ok(((value as u32).to_be() as i64) & 0xffff_ffff))
                .map_err(error)?,
        ),
        (
            "ntohs",
            vm.create_function(|_, value: i64| Ok(((value as u16).to_be() as i64) & 0xffff))
                .map_err(error)?,
        ),
        (
            "ntohl",
            vm.create_function(|_, value: i64| Ok(((value as u32).to_be() as i64) & 0xffff_ffff))
                .map_err(error)?,
        ),
    ])
}

#[cfg(test)]
mod tests {
    use super::*;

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
               return backend.RESULT.SUCCESS, string.format('%d %d %d', n, l, back)\n\
             end\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-6");
        let reply = script.call("order", &mut context, b"").expect("call");
        // 80 is 0x0050, which is 0x5000 read the other way; 16909060 is 0x01020304, which is 0x04030201
        // - 67305985 - read the other way. The first version of this expected the unswapped value and was
        // wrong about the code rather than the other way round.
        assert_eq!(reply.data, Returned::Changed(b"20480 67305985 80".to_vec()));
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
    fn the_modules_that_are_not_here_fail_loudly() {
        let path = script(
            "nocrpyto",
            "function use(self, data)\n  return 0, crypto.bytes(data)\nend\n",
        );
        let mut script = Script::load(&path, "u", "p", "m").expect("load");
        let mut context = Context::naming("example.test", 443, "uid-8");
        let e = script
            .call("use", &mut context, b"x")
            .expect_err("crypto is not registered");
        assert!(e.contains("crypto"), "got: {e}");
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
