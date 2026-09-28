//! `DLWSudokuConfig` / `createSudokuSettings` clone: how the binary maps a
//! server description onto method/table/padding/httpmask settings.

use super::httpmask;

/// `wa_sudoku_client_new` default feature mask:
/// OPEN_TCP | MUX | UOT | KEEPALIVE.
pub const DEFAULT_FEATURES: u32 = 0x17;

pub const METHOD_CHACHA: u8 = 0;
pub const METHOD_NONE: u8 = 1;
pub const METHOD_AES128: u8 = 2;

#[derive(Clone, Debug)]
pub struct HttpMaskCfg {
    pub mode: u8,
    pub tls: bool,
    /// Parsed `host` option authority: host part (None when empty).
    pub host: Option<String>,
    pub port: u16,
    pub explicit_port: bool,
    pub path_root: String,
}

#[derive(Clone, Debug)]
pub struct Cfg {
    pub method: u8,
    pub table_mode: String,
    /// Custom table patterns, de-duplicated preserving order; ≤255 entries.
    /// `custom-tables` (array or comma string) wins over `custom-table`.
    pub custom_tables: Vec<String>,
    pub pad_min: u8,
    pub pad_max: u8,
    pub packed_downlink: bool,
    pub features: u32,
    pub httpmask: Option<HttpMaskCfg>,
    /// `DLWServer.mux && !xtls && !isSingle* && !pluginMux && !http2`.
    pub native_mux: bool,
    /// Raw `password` — trimmed by `aead_seed` where the binary does.
    pub seed: String,
    /// `host`/`finalPort` used for dialing and the mask Host fallback.
    pub server_host: String,
    pub server_port: u16,
    pub server_addr: String,
    /// `finalHost:finalPort` — fresh port pick per connect.
    pub dial: crate::backend::DialAddr,
}

fn trim(s: &str) -> &str {
    s.trim_matches(|c: char| matches!(c, '\t' | '\n' | '\x0b' | '\x0c' | '\r' | ' '))
}

/// `sub_1001150B8`: NSString stays, NSNumber becomes its decimal string.
fn opt_str<'a>(opts: &'a serde_json::Map<String, serde_json::Value>, key: &str) -> Option<String> {
    match opts.get(key) {
        Some(serde_json::Value::String(s)) => Some(s.clone()),
        Some(serde_json::Value::Number(n)) => Some(n.to_string()),
        _ => None,
    }
}

/// `intValueForKey:fallback:` — `intValue` coercion or the fallback.
fn opt_int(opts: &serde_json::Map<String, serde_json::Value>, key: &str, fallback: i64) -> i64 {
    match opts.get(key) {
        Some(serde_json::Value::Number(n)) => n.as_i64().unwrap_or(fallback),
        Some(serde_json::Value::Bool(b)) => *b as i64,
        Some(serde_json::Value::String(s)) => integer_value(s).unwrap_or(fallback),
        _ => fallback,
    }
}

/// NSString `integerValue`: skip whitespace, optional sign, leading digits.
fn integer_value(s: &str) -> Option<i64> {
    let t = s.trim_start();
    let (sign, t) = match t.strip_prefix('-') {
        Some(r) => (-1i64, r),
        None => (1i64, t.strip_prefix('+').unwrap_or(t)),
    };
    let digits: String = t.chars().take_while(|c| c.is_ascii_digit()).collect();
    if digits.is_empty() {
        return Some(0);
    }
    digits.parse::<i64>().ok().map(|v| sign * v).or(Some(0))
}

/// `sub_1001149A0(v, fallback)`: `boolValue` when the object responds to it,
/// else the fallback. NSString boolValue: first char in `yYtT` or digit 1-9.
fn bool_value(v: &serde_json::Value, fallback: bool) -> bool {
    match v {
        serde_json::Value::Bool(b) => *b,
        serde_json::Value::Number(n) => n.as_i64().map(|x| x != 0).unwrap_or(fallback),
        serde_json::Value::String(s) => {
            matches!(
                s.as_bytes().first(),
                Some(b'y') | Some(b'Y') | Some(b't') | Some(b'T') | Some(b'1'..=b'9')
            )
        }
        _ => fallback,
    }
}

fn opt_bool(opts: &serde_json::Map<String, serde_json::Value>, key: &str, fallback: bool) -> bool {
    match opts.get(key) {
        Some(v) => bool_value(v, fallback),
        None => fallback,
    }
}

/// `wa_sudoku_normalize_padding`: min clamped to ≤100, max to ≤100, and
/// max raised to at least min.
pub fn normalize_padding(min: i64, max: i64) -> (u8, u8) {
    let min = min.clamp(0, 100) as u8;
    let max = (max.clamp(0, 100) as u8).max(min);
    (min, max)
}

/// `wa_sudoku_packed_downlink_from_enable_pure`: `v == 0`.
pub fn packed_from_enable_pure(v: bool) -> bool {
    !v
}

/// `parseHTTPMaskAuthority` — `(host, port, explicit)`; see the ObjC clone
/// notes in the crate docs. Empty/broken input yields `(None, 0, false)`.
fn parse_authority(s: &str) -> (Option<String>, u16, bool) {
    if s.is_empty() {
        return (None, 0, false);
    }
    let (host, port_s): (String, Option<&str>) = if let Some(rest) = s.strip_prefix('[') {
        let Some(rb) = rest.find(']') else {
            return (None, 0, false);
        };
        let after = &rest[rb + 1..];
        (
            rest[..rb].to_string(),
            after.strip_prefix(':').filter(|_| !after.is_empty()),
        )
    } else {
        match s.matches(':').count() {
            1 => {
                let i = s.find(':').unwrap();
                (s[..i].to_string(), Some(&s[i + 1..]))
            }
            _ => (s.to_string(), None),
        }
    };
    let (mut port, mut explicit) = (0u16, false);
    if let Some(p) = port_s {
        if let Ok(v) = p.parse::<u32>() {
            if (1..=65535).contains(&v) && p == v.to_string() {
                port = v as u16;
                explicit = true;
            }
        }
    }
    (
        if host.is_empty() { None } else { Some(host) },
        port,
        explicit,
    )
}

/// `parseHTTPMask` — returns `Some(cfg)` when the mask is enabled.
/// `Err(())` marks `validHTTPMask = 0` (unknown/split mode or bad path root).
fn parse_httpmask(
    obfs: &str,
    opts: &serde_json::Map<String, serde_json::Value>,
) -> Result<Option<HttpMaskCfg>, ()> {
    let nested = match opts.get("httpmask") {
        Some(serde_json::Value::Object(m)) => Some(m),
        _ => None,
    };
    let mut enabled = obfs.is_empty() || obfs.eq_ignore_ascii_case("httpmask");
    if let Some(v) = opts.get("http-mask") {
        enabled = bool_value(v, enabled);
    }
    if let Some(m) = nested {
        if let Some(v) = m.get("disable") {
            enabled = !bool_value(v, false);
        }
    }
    if !enabled {
        return Ok(None);
    }
    let nopt = |key: &str| nested.and_then(|m| opt_str(m, key));
    let mode_s = nopt("mode")
        .or_else(|| opt_str(opts, "http-mask-mode"))
        .unwrap_or_else(|| "legacy".into());
    let mode = match httpmask::mode_parse(&mode_s) {
        Some(m) if !httpmask::mode_uses_split_transport(m) => m,
        _ => return Err(()),
    };
    let tls = match nested.and_then(|m| m.get("tls")) {
        Some(v) => bool_value(v, false),
        None => opt_bool(opts, "http-mask-tls", false),
    };
    let host_s = nopt("host").or_else(|| opt_str(opts, "http-mask-host"));
    let (host, port, explicit_port) = host_s
        .as_deref()
        .map(parse_authority)
        .unwrap_or((None, 0, false));
    let path_root = match nopt("path-root").or_else(|| opt_str(opts, "path-root")) {
        Some(s) if !s.is_empty() => match httpmask::normalize_path_root(&s) {
            Some(r) => r,
            None => return Err(()),
        },
        _ => String::new(),
    };
    Ok(Some(HttpMaskCfg {
        mode,
        tls,
        host,
        port,
        explicit_port,
        path_root,
    }))
}

impl Cfg {
    /// `-[DLWServer sudoku_config]` + `createSudokuSettings` + the option
    /// readers, collapsed onto our `Server` description.
    pub fn parse(srv: &crate::backend::Server) -> Result<Cfg, String> {
        if srv.password.is_empty() {
            return Err("sudoku: password required".into());
        }
        let method = match srv.method.to_lowercase().as_str() {
            "" | "chacha20-poly1305" => METHOD_CHACHA,
            "none" => METHOD_NONE,
            "aes-128-gcm" => METHOD_AES128,
            other => return Err(format!("sudoku: unsupported method {other:?}")),
        };

        let opts: serde_json::Map<String, serde_json::Value> =
            serde_json::from_str::<serde_json::Value>(&srv.obfs_param)
                .ok()
                .and_then(|v| v.get("options")?.as_object().cloned())
                .unwrap_or_default();

        let table_mode = opt_str(&opts, "table-type").unwrap_or_else(|| "prefer_entropy".into());

        let mut seen = std::collections::HashSet::new();
        let mut customs: Vec<String> = Vec::new();
        let push =
            |s: String, seen: &mut std::collections::HashSet<String>, out: &mut Vec<String>| {
                let t = trim(&s);
                if !t.is_empty() && seen.insert(t.to_string()) {
                    out.push(t.to_string());
                }
            };
        match opts.get("custom-tables") {
            Some(serde_json::Value::Array(list)) => {
                for v in list {
                    if let Some(s) = v.as_str() {
                        push(s.to_string(), &mut seen, &mut customs);
                    }
                }
            }
            Some(serde_json::Value::String(s)) => {
                for part in s.split(',') {
                    push(part.to_string(), &mut seen, &mut customs);
                }
            }
            _ => {}
        }
        if customs.is_empty() {
            if let Some(s) = opt_str(&opts, "custom-table") {
                if !trim(&s).is_empty() {
                    customs.push(trim(&s).to_string());
                }
            }
        }
        if customs.len() > 0xFF {
            return Err("sudoku: too many custom tables".into());
        }

        let (pad_min, pad_max) = normalize_padding(
            opt_int(&opts, "padding-min", 10),
            opt_int(&opts, "padding-max", 30),
        );

        let packed_downlink = match opts.get("enable-pure-downlink") {
            Some(v) => packed_from_enable_pure(bool_value(v, true)),
            None => false,
        };

        let httpmask = parse_httpmask(&srv.obfs, &opts).map_err(|_| {
            "sudoku: HTTP mask configuration is invalid or requires split tunnel transport"
                .to_string()
        })?;

        let server_addr = if srv.host.contains(':') && !srv.host.starts_with('[') {
            format!("[{}]:{}", srv.host, srv.port)
        } else {
            format!("{}:{}", srv.host, srv.port)
        };

        Ok(Cfg {
            method,
            table_mode,
            custom_tables: customs,
            pad_min,
            pad_max,
            packed_downlink,
            features: DEFAULT_FEATURES,
            httpmask,
            native_mux: srv.mux,
            seed: srv.password.clone(),
            server_host: srv.host.clone(),
            server_port: srv.port,
            server_addr,
            dial: srv.dial_addr(),
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::backend::Server;

    fn srv_with_opts(obfs: &str, opts: &str) -> Server {
        let mut s = Server::default();
        s.password = "pw".into();
        s.host = "srv.example".into();
        s.port = 443;
        s.obfs = obfs.into();
        s.obfs_param = format!("{{\"options\":{opts}}}");
        s
    }

    #[test]
    fn defaults_match_binary() {
        let c = Cfg::parse(&srv_with_opts("x", "{}")).unwrap();
        assert_eq!(c.method, METHOD_CHACHA);
        assert_eq!(c.table_mode, "prefer_entropy");
        assert_eq!((c.pad_min, c.pad_max), (10, 30));
        assert!(!c.packed_downlink); // absent enable-pure-downlink → 0
        assert_eq!(c.features, DEFAULT_FEATURES);
        assert!(c.custom_tables.is_empty());
        assert_eq!(c.server_addr, "srv.example:443");
    }

    #[test]
    fn method_validation() {
        let mut s = srv_with_opts("x", "{}");
        s.method = "aes-128-gcm".into();
        assert_eq!(Cfg::parse(&s).unwrap().method, METHOD_AES128);
        s.method = "none".into();
        assert_eq!(Cfg::parse(&s).unwrap().method, METHOD_NONE);
        s.method = "bogus".into();
        assert!(Cfg::parse(&s).is_err());
        let mut s2 = srv_with_opts("x", "{}");
        s2.password = String::new();
        assert!(Cfg::parse(&s2).is_err());
    }

    #[test]
    fn padding_normalization() {
        assert_eq!(normalize_padding(10, 30), (10, 30));
        assert_eq!(normalize_padding(200, 5), (100, 100)); // min clamped, max raised
        assert_eq!(normalize_padding(-3, -1), (0, 0));
        assert_eq!(normalize_padding(50, 20), (50, 50));
    }

    #[test]
    fn custom_tables_collect_dedup() {
        let s = srv_with_opts("x", r#"{"custom-tables":["a"," b ","a","","c"]}"#);
        assert_eq!(Cfg::parse(&s).unwrap().custom_tables, ["a", "b", "c"]);
        // Comma-separated string form.
        let s2 = srv_with_opts("x", r#"{"custom-tables":"a, b ,a,,c"}"#);
        assert_eq!(Cfg::parse(&s2).unwrap().custom_tables, ["a", "b", "c"]);
        // Singular fallback when the list is absent.
        let s3 = srv_with_opts("x", r#"{"custom-table":"solo"}"#);
        assert_eq!(Cfg::parse(&s3).unwrap().custom_tables, ["solo"]);
        // List wins over singular.
        let s4 = srv_with_opts("x", r#"{"custom-tables":["x"],"custom-table":"y"}"#);
        assert_eq!(Cfg::parse(&s4).unwrap().custom_tables, ["x"]);
        // Over 255 → reject.
        let big: Vec<String> = (0..256).map(|i| format!("\"t{i}\"")).collect();
        let s5 = srv_with_opts("x", &format!("{{\"custom-tables\":[{}]}}", big.join(",")));
        assert!(Cfg::parse(&s5).is_err());
    }

    #[test]
    fn pure_downlink_flag() {
        // Absent → packed off; present true → !pure = packed on.
        let s = srv_with_opts("x", "{}");
        assert!(!Cfg::parse(&s).unwrap().packed_downlink);
        let s2 = srv_with_opts("x", r#"{"enable-pure-downlink":true}"#);
        assert!(!Cfg::parse(&s2).unwrap().packed_downlink);
        let s3 = srv_with_opts("x", r#"{"enable-pure-downlink":false}"#);
        assert!(Cfg::parse(&s3).unwrap().packed_downlink);
        // NSString-style bool: "yes" → pure → not packed.
        let s4 = srv_with_opts("x", r#"{"enable-pure-downlink":"yes"}"#);
        assert!(!Cfg::parse(&s4).unwrap().packed_downlink);
    }

    #[test]
    fn httpmask_default_and_disable() {
        // obfs == "httpmask" → mask enabled, legacy mode default.
        let c = Cfg::parse(&srv_with_opts("httpmask", "{}")).unwrap();
        let m = c.httpmask.expect("mask");
        assert_eq!(m.mode, 0);
        assert!(!m.tls);
        assert_eq!(m.path_root, "");
        // Empty obfs ALSO enables (the binary's `length==0 → v6=1`).
        let c2 = Cfg::parse(&srv_with_opts("", "{}")).unwrap();
        assert!(c2.httpmask.is_some());
        // Non-mask obfs name → no mask.
        let c3 = Cfg::parse(&srv_with_opts("simple-obfs", "{}")).unwrap();
        assert!(c3.httpmask.is_none());
        // http-mask: false overrides even obfs=httpmask.
        let c4 = Cfg::parse(&srv_with_opts("httpmask", r#"{"http-mask":false}"#)).unwrap();
        assert!(c4.httpmask.is_none());
        // nested disable.
        let c5 = Cfg::parse(&srv_with_opts(
            "httpmask",
            r#"{"httpmask":{"disable":true}}"#,
        ))
        .unwrap();
        assert!(c5.httpmask.is_none());
    }

    #[test]
    fn httpmask_modes_and_options() {
        let c = Cfg::parse(&srv_with_opts(
            "httpmask",
            r#"{"httpmask":{"mode":"ws","tls":true,"host":"cdn.example:8443","path-root":"/api"}}"#,
        ))
        .unwrap();
        let m = c.httpmask.unwrap();
        assert_eq!(m.mode, 1);
        assert!(m.tls);
        assert_eq!(m.host.as_deref(), Some("cdn.example"));
        assert_eq!(m.port, 8443);
        assert!(m.explicit_port);
        assert_eq!(m.path_root, "/api");
        // Flat keys work too.
        let c2 = Cfg::parse(&srv_with_opts(
            "httpmask",
            r#"{"http-mask-mode":"ws","http-mask-tls":true,"http-mask-host":"h:9000","path-root":"r"}"#,
        ))
        .unwrap();
        let m2 = c2.httpmask.unwrap();
        assert_eq!(m2.mode, 1);
        assert_eq!(m2.host.as_deref(), Some("h"));
        assert_eq!(m2.path_root, "/r"); // normalize adds the leading slash
                                        // Split-transport modes are rejected.
        for mode in ["stream", "poll", "auto"] {
            let s = srv_with_opts(
                "httpmask",
                &format!(r#"{{"httpmask":{{"mode":"{mode}"}}}}"#),
            );
            assert!(Cfg::parse(&s).is_err(), "mode {mode}");
        }
        // Unknown mode rejected.
        let s2 = srv_with_opts("httpmask", r#"{"httpmask":{"mode":"zzz"}}"#);
        assert!(Cfg::parse(&s2).is_err());
    }

    #[test]
    fn authority_parsing() {
        assert_eq!(parse_authority(""), (None, 0, false));
        assert_eq!(
            parse_authority("h.example:8443"),
            (Some("h.example".into()), 8443, true)
        );
        assert_eq!(
            parse_authority("[::1]:9000"),
            (Some("::1".into()), 9000, true)
        );
        assert_eq!(
            parse_authority("::1"), // bare v6 — multiple colons, no port
            (Some("::1".into()), 0, false)
        );
        assert_eq!(
            parse_authority("h:abc"), // non-numeric port → not explicit
            (Some("h".into()), 0, false)
        );
        assert_eq!(parse_authority("[::1"), (None, 0, false));
    }

    #[test]
    fn integer_value_coercion() {
        assert_eq!(integer_value("42"), Some(42));
        assert_eq!(integer_value("  -7x"), Some(-7));
        assert_eq!(integer_value("+9"), Some(9));
        assert_eq!(integer_value("abc"), Some(0)); // NSString integerValue → 0
    }
}
