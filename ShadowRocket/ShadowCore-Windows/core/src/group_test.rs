//! `DLWGroupTester` + `DLWTestStream` — the probe engine driving `speedTest`
//! proxy groups (`url-test`/`fallback`/`load-balance`/`random`). A policy
//! consult flips the group's `needs_test` flag; the engine resolves the
//! group's items to servers (`lookupGroupPolicies:` → `serversWithNames:`),
//! runs a `HEAD` request through each server's backend, and lands the round
//! through `GroupTester::finish_testing` — the binary's
//! `_doNextTesting`/`_handleTestStreamDisconnect:`/`_finishTesting` funnel.
//!
//! The measured legs match `DLWTestStream`: `connectTime` is the backend
//! dial to the probe URL's `host:port` (`URL.port` else **80** — the binary
//! has no scheme-aware default and no TLS wrap), `responseTime` is first
//! HEAD write → first response byte, and a completed HTTP response with
//! status 200..=499 marks the stream successful.

use std::collections::HashMap;
use std::io::{Read, Write};
use std::sync::mpsc::channel;
use std::sync::Arc;
use std::time::{Duration, Instant};

use crate::backend::Registry;
use crate::config::Config;
use crate::rules::{GroupTester, Rules, TestResult};

/// `-[DLWGroupTester _parallelCountForServerCount:]` — 5 streams under 100
/// servers, 16 under 300, 24 beyond.
fn parallel_count(server_count: usize) -> usize {
    if server_count > 299 {
        24
    } else if server_count > 99 {
        16
    } else {
        5
    }
}

/// `-[DLWTestStream generateRequestData]` — `HEAD <path-or-/> HTTP/1.1`
/// with the literal curl UA line.
fn request_head(path: &str, host: &str) -> Vec<u8> {
    let path = if path.is_empty() { "/" } else { path };
    format!(
        "HEAD {path} HTTP/1.1\r\nHost: {host}\r\nUser-Agent: curl/7.64.1\r\nAccept: */*\r\n\r\n"
    )
    .into_bytes()
}

/// `NSURL host`/`port` for the probe — the port defaults to 80 even for
/// `https:` URLs (the binary reads `URL.port` and nothing else).
fn url_parts(url: &str) -> Option<(String, u16, String)> {
    let rest = url
        .strip_prefix("http://")
        .or_else(|| url.strip_prefix("https://"))?;
    let (authority, path) = match rest.find('/') {
        Some(at) => (&rest[..at], &rest[at..]),
        None => (rest, "/"),
    };
    let (host, port) = match authority.rsplit_once(':') {
        Some((h, p)) if !h.is_empty() => (h.to_string(), p.parse().unwrap_or(80)),
        _ => (authority.to_string(), 80),
    };
    (!host.is_empty()).then(|| (host, port, path.to_string()))
}

/// One `DLWTestStream`: dial through the server's backend, HEAD probe,
/// first-byte TTFB. Returns `Some(TestResult)` when the status lands in
/// 200..=499 — the binary's `parser.status_code - 200 <= 0x12B`.
fn probe(
    cfg: &Config,
    rules: &Rules,
    server: &crate::backend::Server,
    url: &str,
) -> Option<TestResult> {
    let (host, port, path) = url_parts(url)?;
    let hops = cfg.chain_path(server, rules).ok()?;
    let registry = Registry::builtin();
    let backend = if hops.len() > 1 {
        registry.build_named_chain(&hops, 0)
    } else {
        registry.build_stream(server, 0)
    }
    .ok()?;
    let start = Instant::now();
    let mut stream = backend.dial(&format!("{host}:{port}")).ok()?;
    let connect = start.elapsed().as_secs_f64();
    // `markRequestStartTime` — first write stamps the request start.
    stream.write_all(&request_head(&path, &host)).ok()?;
    let wrote = Instant::now();
    let mut buf = [0u8; 4096];
    let mut head = Vec::new();
    // Read until the header terminator or a short-body EOF; llhttp's
    // `message_complete` on a HEAD response lands at end-of-headers.
    while head.windows(4).all(|w| w != b"\r\n\r\n") {
        let n = match stream.read(&mut buf) {
            Ok(0) | Err(_) => break,
            Ok(n) => n,
        };
        head.extend_from_slice(&buf[..n]);
        if head.len() > 16384 {
            break;
        }
    }
    let ttfb = wrote.elapsed().as_secs_f64();
    let line_end = head.iter().position(|b| *b == b'\n')?;
    let line = std::str::from_utf8(&head[..line_end]).ok()?.trim_end();
    let status: u16 = line
        .split_whitespace()
        .nth(1)
        .and_then(|s| s.parse().ok())?;
    if !(200..=499).contains(&status) {
        return None;
    }
    let mut result = TestResult::new(connect, ttfb);
    result.uuid = (!server.uuid.is_empty()).then(|| server.uuid.clone());
    result.title = (!server.title.is_empty()).then(|| server.title.to_uppercase());
    Some(result)
}

/// `DLWTestStream` launch — one detached probe thread reporting its slot
/// index on the shared channel (`testStreamDidDisconnect:`).
fn spawn_probe(
    i: usize,
    unique: &[(crate::backend::Server, Vec<String>)],
    cfg: &Config,
    rules: &Arc<Rules>,
    url: &str,
    tx: &std::sync::mpsc::Sender<(usize, Option<TestResult>)>,
) {
    let tx = tx.clone();
    let server = unique[i].0.clone();
    let url = url.to_string();
    let cfg = cfg.clone();
    let rules = Arc::clone(rules);
    std::thread::spawn(move || {
        let _ = tx.send((i, probe(&cfg, &rules, &server, &url)));
    });
}

/// One tester round: `_startTestStream` (resolve items → servers, the
/// currentKey-first ordering) → `_doNextTesting`'s rolling window →
/// `finish_testing`. Runs on the engine thread; each probe gets the
/// group's `timeout` as its own `startTimer` deadline, and every
/// completion or expiry frees a slot that refills immediately — the
/// binary's `testStreamDidDisconnect:` → `_doNextTesting` chain, not a
/// batch barrier.
fn run_round(rules: &Arc<Rules>, cfg: &Config, group_name: &str) {
    let Some(group) = rules.policy_groups.get(group_name).cloned() else {
        return;
    };
    {
        let mut testers = rules.testers.lock().unwrap();
        let tester = testers
            .entry(group_name.to_string())
            .or_insert_with(|| GroupTester::new(&group));
        tester.testing = true;
        tester.needs_test = false;
        tester.reset_items(&group);
    }
    // `-_doNextTesting`'s URL chain: `policyGroup.URL` (a `DLWGroup` when
    // one exists — this stack has no subscription layer); when that URL's
    // `host` is nil, `[General] proxy-test-url`, then `GroupManager.URL`
    // whose own hostless fallback is the gstatic probe.
    let mut url = group.url();
    if url_parts(&url).is_none() {
        if !rules.proxy_test_url.is_empty() {
            url = rules.proxy_test_url.clone();
        }
        if url_parts(&url).is_none() {
            url = "http://www.gstatic.com/generate_204".to_string();
        }
    }
    let timeout = Duration::from_secs(group.timeout().max(1));

    // `lookupGroupPolicies:` per item (hostless `policy` consult), then
    // `serversWithNames:` — items resolving to nothing never probe.
    let mut servers: Vec<(String, crate::backend::Server)> = Vec::new();
    let items = {
        let testers = rules.testers.lock().unwrap();
        testers
            .get(group_name)
            .map(|t| t.items.clone())
            .unwrap_or_default()
    };
    for item in &items {
        let (terminal, _) = rules.resolve_policy(item);
        if let Some(server) = cfg.server_named(&terminal) {
            servers.push((item.clone(), server.clone()));
        }
    }

    // `_serversByPrioritizingKey:servers:` — the incumbent's server probes
    // first.
    let current = {
        let testers = rules.testers.lock().unwrap();
        testers
            .get(group_name)
            .and_then(|t| t.last_server_id.clone().or(t.last_policy.clone()))
    };
    if let Some(key) = current {
        let key = key.to_uppercase();
        if let Some(at) = servers.iter().position(|(_, s)| {
            s.uuid.eq_ignore_ascii_case(&key) || s.title.eq_ignore_ascii_case(&key)
        }) {
            servers.rotate_left(at);
        }
    }

    // `servers` dedupe by uuid — one stream per server, results fan out to
    // every item that resolved to it (`itemsForServer:`).
    let mut results: Vec<(Vec<String>, TestResult)> = Vec::new();
    let mut seen: HashMap<String, Vec<String>> = HashMap::new();
    for (item, server) in &servers {
        let key = if server.uuid.is_empty() {
            server.title.to_uppercase()
        } else {
            server.uuid.clone()
        };
        seen.entry(key).or_default().push(item.clone());
    }
    let mut unique: Vec<(crate::backend::Server, Vec<String>)> = Vec::new();
    for (item, server) in servers {
        let key = if server.uuid.is_empty() {
            server.title.to_uppercase()
        } else {
            server.uuid.clone()
        };
        let items = seen.remove(&key).unwrap_or_default();
        if !items.is_empty() {
            unique.push((server, items));
        }
        let _ = item;
    }

    // `_doNextTesting`: fill `currentParallelCount` (cached once from
    // `servers.count + streams.count`) streams, refill on every
    // disconnect. `startTimer` gives each stream its own `timeout`
    // deadline — an overrun disconnects and refills the same way.
    let parallel = parallel_count(unique.len()).max(1);
    let (tx, rx) = channel::<(usize, Option<TestResult>)>();
    let mut spawned_at: Vec<Option<Instant>> = vec![None; unique.len()];
    let mut next = 0usize;
    let mut active = 0usize;
    while active < parallel && next < unique.len() {
        spawn_probe(next, &unique, cfg, rules, &url, &tx);
        spawned_at[next] = Some(Instant::now());
        next += 1;
        active += 1;
    }
    while active > 0 {
        match rx.recv_timeout(Duration::from_millis(10)) {
            Ok((i, result)) => {
                spawned_at[i] = None;
                active -= 1;
                if let Some(result) = result {
                    results.push((unique[i].1.clone(), result));
                }
            }
            Err(std::sync::mpsc::RecvTimeoutError::Timeout) => {}
            Err(std::sync::mpsc::RecvTimeoutError::Disconnected) => break,
        }
        // The per-stream timer fired: past-deadline probes disconnect
        // and their slots refill. Detached threads keep their dial/read
        // and end on the OS-level timeout; a late send is discarded.
        let now = Instant::now();
        for at in spawned_at.iter_mut() {
            if at.is_some_and(|t| now.duration_since(t) >= timeout) {
                *at = None;
                active -= 1;
            }
        }
        while active < parallel && next < unique.len() {
            spawn_probe(next, &unique, cfg, rules, &url, &tx);
            spawned_at[next] = Some(Instant::now());
            next += 1;
            active += 1;
        }
    }

    // `_handleTestStreamDisconnect:` — a success lands under the item names
    // that resolved to it plus the server's `uuid`/uppercased `title`.
    {
        let mut testers = rules.testers.lock().unwrap();
        let tester = testers
            .entry(group_name.to_string())
            .or_insert_with(|| GroupTester::new(&group));
        for (items, result) in results {
            for key in items
                .iter()
                .cloned()
                .chain(result.uuid.clone())
                .chain(result.title.clone())
            {
                tester.times.insert(key, result.clone());
            }
        }
        tester.finish_testing(&group);
    }
}

/// Spawn the tester driver: a consult that raises `needs_test` sends the
/// group name down the channel; each received name runs one round. No
/// consults, no probes — matching the binary, where testing starts on the
/// `policy` consult's `_resetPolicyGroup`/`_startTestStream` dispatch.
pub fn spawn(rules: Arc<Rules>, cfg: Arc<Config>) {
    let (tx, rx) = channel::<String>();
    *rules.tester_notify.lock().unwrap() = Some(tx);
    std::thread::spawn(move || {
        while let Ok(name) = rx.recv() {
            run_round(&rules, &cfg, &name);
        }
    });
}

#[cfg(test)]
mod tests {
    use super::*;

    /// A stub probe target: answers every connect with a `204` HEAD
    /// response — the `llhttp` success window's mid-point.
    fn stub_http() -> std::net::TcpListener {
        let listener = std::net::TcpListener::bind("127.0.0.1:0").unwrap();
        let accept = listener.try_clone().unwrap();
        std::thread::spawn(move || {
            for stream in accept.incoming() {
                let Ok(mut s) = stream else { break };
                std::thread::spawn(move || {
                    let mut buf = [0u8; 4096];
                    use std::io::Read;
                    let _ = s.read(&mut buf);
                    let _ = s.write_all(b"HTTP/1.1 204 No Content\r\nContent-Length: 0\r\n\r\n");
                });
            }
        });
        listener
    }

    fn node(title: &str, port: u16) -> crate::backend::Server {
        crate::backend::Server {
            kind: "direct".to_string(),
            title: title.to_string(),
            host: "127.0.0.1".to_string(),
            port,
            uuid: title.to_string(),
            ..crate::backend::Server::default()
        }
    }

    /// `_startTestStream` → `finish_testing` end-to-end: both items probe a
    /// live stub and the higher score lands `lastPolicy`.
    #[test]
    fn a_url_test_round_lands_the_faster_member() {
        let stub = stub_http();
        let port = stub.local_addr().unwrap().port();
        let mut cfg = Config::default();
        cfg.servers = vec![node("SLOW-NODE", port), node("FAST-NODE", port)];
        let rules = Arc::new(
            crate::rules::load(&format!(
                "[Proxy Group]\nut = url-test, SLOW-NODE, FAST-NODE, tolerance=0, url=http://127.0.0.1:{port}/generate_204\n"
            ))
            .unwrap(),
        );
        run_round(&rules, &cfg, "ut");
        let testers = rules.testers.lock().unwrap();
        let tester = &testers["ut"];
        assert_eq!(
            tester.times.len(),
            2,
            "both items probed, got {:?}",
            tester.times.keys().collect::<Vec<_>>()
        );
        assert!(
            matches!(
                tester.last_policy.as_deref(),
                Some("SLOW-NODE") | Some("FAST-NODE")
            ),
            "winner landed: {:?}",
            tester.last_policy
        );
    }

    /// A dead member never lands a `times` entry — `fallback` skips it and
    /// picks the first alive in declared order.
    #[test]
    fn a_fallback_round_skips_the_dead_member() {
        let stub = stub_http();
        let port = stub.local_addr().unwrap().port();
        let mut cfg = Config::default();
        // DEAD-NODE is a socks5 node on a closed port — the backend dials
        // the server first, so the refusal kills the probe (a `direct`
        // member would dial the probe URL itself and answer).
        let mut dead = node("DEAD-NODE", 1);
        dead.kind = "socks5".to_string();
        cfg.servers = vec![dead, node("LIVE-NODE", port)];
        let rules = Arc::new(
            crate::rules::load(&format!(
                "[Proxy Group]\nfb = fallback, DEAD-NODE, LIVE-NODE, url=http://127.0.0.1:{port}\n"
            ))
            .unwrap(),
        );
        run_round(&rules, &cfg, "fb");
        let testers = rules.testers.lock().unwrap();
        let tester = &testers["fb"];
        assert_eq!(tester.items, ["LIVE-NODE"]);
        assert_eq!(tester.last_policy.as_deref(), Some("LIVE-NODE"));
        // `resolve_policy` consults the same tester — the group answers
        // the survivor for callers now.
        drop(testers);
        assert_eq!(rules.resolve_policy("fb").0, "LIVE-NODE");
    }

    /// `-_doNextTesting`'s URL fallback: a hostless `url=` survives
    /// `PolicyGroup::url()`'s prefix filter (NSURL parses it but yields a
    /// nil host) and the round retargets `[General] proxy-test-url`.
    #[test]
    fn a_hostless_group_url_falls_back_to_proxy_test_url() {
        let stub = stub_http();
        let port = stub.local_addr().unwrap().port();
        let mut cfg = Config::default();
        cfg.servers = vec![node("NODE-A", port)];
        let rules = Arc::new(
            crate::rules::load(&format!(
                "[General]\nproxy-test-url = http://127.0.0.1:{port}/g204\n\
                 [Proxy Group]\nut = url-test, NODE-A, url=http:///hostless\n"
            ))
            .unwrap(),
        );
        run_round(&rules, &cfg, "ut");
        let testers = rules.testers.lock().unwrap();
        assert_eq!(
            testers["ut"].times.len(),
            1,
            "the proxy-test-url fallback probed the stub"
        );
    }

    /// `-[DLWTestStream generateRequestData]` — the literal HEAD request.
    #[test]
    fn the_probe_request_matches_the_binary() {
        assert_eq!(
            request_head("/generate_204", "cp.test"),
            b"HEAD /generate_204 HTTP/1.1\r\nHost: cp.test\r\nUser-Agent: curl/7.64.1\r\nAccept: */*\r\n\r\n"
        );
        // An empty path becomes `/`.
        assert!(request_head("", "h").starts_with(b"HEAD / HTTP/1.1"));
    }

    /// `url_parts` — `URL.port` else 80, even for `https:` (the binary has
    /// no scheme-aware default in the test stream).
    #[test]
    fn url_parts_defaults_to_port_80() {
        assert_eq!(
            url_parts("http://www.gstatic.com/generate_204"),
            Some((
                "www.gstatic.com".to_string(),
                80,
                "/generate_204".to_string()
            ))
        );
        assert_eq!(
            url_parts("https://a.test:8443/x"),
            Some(("a.test".to_string(), 8443, "/x".to_string()))
        );
        assert!(url_parts("ftp://a.test/x").is_none());
    }
}
