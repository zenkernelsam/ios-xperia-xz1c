//! Traffic statistics (§6.25, with the runtime counters of §2.4).
//!
//! The engine's `DLWNetworkUsage` is a singleton whose counters are accumulated where bytes cross
//! (`directInBytes`/`directOutBytes`/`proxyInBytes`/`proxyOutBytes`/`reject` in `DLWTcpStream`'s
//! write path), and whose SQLite table (`statistics(wifi_bytes, ...)`) is the persistence half.
//! This is the counter half: "in" is what came back to the device, "out" is what it sent, and the
//! route is the one the flow was opened with.
//!
//! Two parts are deliberately not here, and both are reasons rather than oversights:
//!
//! - The `wifi_bytes`/cellular split needs an answer from the OS about which interface carried the
//!   bytes, and the spec does not record how the engine asks. Guessing it would put a number in a
//!   table that means nothing.
//! - The SQLite file needs a database engine for one table. The numbers are what the app's
//!   `stats.read` action asks for, and they are what has to be right where the bytes are - which is
//!   where this is wired.
//!
//! A refusal is counted once, not once per byte: the engine keeps `reject` beside the byte counters
//! and it is the number of flows it refused.

use std::sync::atomic::{AtomicU64, Ordering};

/// Which way a flow left this device.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Route {
    /// The device's own route: a `DIRECT` rule, or no rule at all.
    Direct,
    /// Through the configured proxy.
    Proxy,
}

impl Route {
    /// The engine's word for this route, which is also what the JSON payload uses.
    pub fn name(self) -> &'static str {
        match self {
            Route::Direct => "direct",
            Route::Proxy => "proxy",
        }
    }
}

/// Which way the bytes went, from the device's point of view.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Direction {
    /// Read back from the far side.
    In,
    /// Written towards the far side.
    Out,
}

/// The counters themselves.
///
/// Atomics rather than a lock, and relaxed rather than ordered: a statistic must not be able to
/// slow down the thing it counts, and these numbers do not order anything else.
#[derive(Debug, Default)]
pub struct Counters {
    direct_in: AtomicU64,
    direct_out: AtomicU64,
    proxy_in: AtomicU64,
    proxy_out: AtomicU64,
    reject: AtomicU64,
}

/// A reading of the counters, under the names the engine keeps them.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq)]
pub struct Usage {
    pub direct_in_bytes: u64,
    pub direct_out_bytes: u64,
    pub proxy_in_bytes: u64,
    pub proxy_out_bytes: u64,
    /// How many flows were refused, which is a count of flows and not of bytes.
    pub reject: u64,
}

impl Counters {
    pub fn new() -> Counters {
        Counters::default()
    }

    /// Add `bytes` to one counter. Called where the bytes cross, so it stays four instructions.
    pub fn add(&self, route: Route, direction: Direction, bytes: u64) {
        let cell = match (route, direction) {
            (Route::Direct, Direction::In) => &self.direct_in,
            (Route::Direct, Direction::Out) => &self.direct_out,
            (Route::Proxy, Direction::In) => &self.proxy_in,
            (Route::Proxy, Direction::Out) => &self.proxy_out,
        };
        cell.fetch_add(bytes, Ordering::Relaxed);
    }

    /// One flow refused.
    pub fn refused(&self) {
        self.reject.fetch_add(1, Ordering::Relaxed);
    }

    pub fn snapshot(&self) -> Usage {
        Usage {
            direct_in_bytes: self.direct_in.load(Ordering::Relaxed),
            direct_out_bytes: self.direct_out.load(Ordering::Relaxed),
            proxy_in_bytes: self.proxy_in.load(Ordering::Relaxed),
            proxy_out_bytes: self.proxy_out.load(Ordering::Relaxed),
            reject: self.reject.load(Ordering::Relaxed),
        }
    }

    /// Back to zero, which is what the engine's `reset` does.
    pub fn reset(&self) {
        for cell in [
            &self.direct_in,
            &self.direct_out,
            &self.proxy_in,
            &self.proxy_out,
            &self.reject,
        ] {
            cell.store(0, Ordering::Relaxed);
        }
    }
}

impl Usage {
    /// The counters as one line, for a startup or shutdown report.
    pub fn line(&self) -> String {
        format!(
            "direct {} in / {} out, proxy {} in / {} out, {} refused",
            self.direct_in_bytes,
            self.direct_out_bytes,
            self.proxy_in_bytes,
            self.proxy_out_bytes,
            self.reject
        )
    }
}

/// The payload `stats.read` answers with.
///
/// The field names are the engine's own (`directInBytes` and the rest of §2.4), because the caller of
/// this action is the app and the app's reader is the engine's - so the spelling is part of the
/// contract rather than a style choice.
#[derive(Clone, Copy, Debug, Default, PartialEq, Eq, serde::Serialize, serde::Deserialize)]
pub struct Stats {
    #[serde(rename = "directInBytes")]
    pub direct_in_bytes: u64,
    #[serde(rename = "directOutBytes")]
    pub direct_out_bytes: u64,
    #[serde(rename = "proxyInBytes")]
    pub proxy_in_bytes: u64,
    #[serde(rename = "proxyOutBytes")]
    pub proxy_out_bytes: u64,
    pub reject: u64,
}

impl From<Usage> for Stats {
    fn from(usage: Usage) -> Stats {
        Stats {
            direct_in_bytes: usage.direct_in_bytes,
            direct_out_bytes: usage.direct_out_bytes,
            proxy_in_bytes: usage.proxy_in_bytes,
            proxy_out_bytes: usage.proxy_out_bytes,
            reject: usage.reject,
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    /// Each counter is its own number: a byte added to one route must not show up on the other, and
    /// a refusal must not look like a byte.
    #[test]
    fn each_counter_counts_its_own_thing() {
        let counters = Counters::new();
        counters.add(Route::Direct, Direction::Out, 10);
        counters.add(Route::Direct, Direction::In, 4);
        counters.add(Route::Proxy, Direction::Out, 7);
        counters.add(Route::Proxy, Direction::In, 1);
        counters.refused();
        counters.refused();

        let usage = counters.snapshot();
        assert_eq!(usage.direct_out_bytes, 10);
        assert_eq!(usage.direct_in_bytes, 4);
        assert_eq!(usage.proxy_out_bytes, 7);
        assert_eq!(usage.proxy_in_bytes, 1);
        assert_eq!(usage.reject, 2);

        // The engine's `reset` covers all five, not the byte ones only.
        counters.reset();
        assert_eq!(counters.snapshot(), Usage::default());
    }

    /// The payload's names are the engine's, and they survive a round trip.
    #[test]
    fn the_payload_uses_the_engines_names() {
        let usage = Usage {
            direct_in_bytes: 1,
            direct_out_bytes: 2,
            proxy_in_bytes: 3,
            proxy_out_bytes: 4,
            reject: 5,
        };
        let json = serde_json::to_string(&Stats::from(usage)).expect("serialise");
        assert!(json.contains("\"directInBytes\":1"), "got: {json}");
        assert!(json.contains("\"proxyOutBytes\":4"), "got: {json}");
        assert!(json.contains("\"reject\":5"), "got: {json}");
        let back: Stats = serde_json::from_str(&json).expect("deserialise");
        assert_eq!(back, Stats::from(usage));
    }

    #[test]
    fn the_line_says_each_counter() {
        let counters = Counters::new();
        counters.add(Route::Direct, Direction::Out, 1024);
        counters.refused();
        let line = counters.snapshot().line();
        assert!(line.contains("direct 0 in / 1024 out"), "got: {line}");
        assert!(line.contains("1 refused"), "got: {line}");
    }
}
