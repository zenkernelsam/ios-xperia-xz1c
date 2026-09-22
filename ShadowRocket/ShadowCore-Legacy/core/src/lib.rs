//! ShadowCore-Legacy: the kernel, as a library.
//!
//! This crate is the kernel and nothing else: the inbound, the backends, the ciphers, the rule
//! engine, the DNS/fake-IP device, the TUN stack and the relay. The command line, the GUI and a
//! mobile binding are *frontends* that build on it - `cli.rs` in this same crate is the one that
//! ships today, and it is deliberately thin: it decides arguments, loads a config and exit codes,
//! and it calls into these modules rather than owning them.
//!
//! That split is the point of the shape (it is the shape v2ray-core, Xray-core, sing-box and
//! mihomo all have, and the reason a new frontend or a new platform is a new crate rather than a
//! fork of the kernel): a second platform adds an adapter, and a second frontend adds a binary.
//! Before this file existed the whole program was one binary crate, so anything else - a Windows
//! frontend, an iOS framework, a benchmark harness that wanted to call the kernel directly - had
//! to either copy it or drive the binary through its command line. `SUPER_HANDOVER.md` §8b-45
//! records what is left of that coupling and what was done about it.
//!
//! Where the platform boundary is: `poller` for readiness, `tun` for the device, `io_util`'s
//! stream trait for the socket handle, and the `#[cfg]` gates beside them. Everything above those
//! is platform-independent by construction, and the modules that are only meaningful on unix
//! (`mux_pool`, `relay_pool`) say so in their declarations below.

// The foundation is built ahead of its users: the cipher dispatch helpers, the
// serial queue and its timer, the pool's statistics and the host-app entry
// points all land in F1-F9 and are covered by their tests, but the layers that
// call them in the binary arrive with U2-U8. Allowing dead code here keeps a
// *real* one visible; delete this attribute once those layers are wired.
#![allow(dead_code)]

pub mod backend;
pub mod buf;
pub mod cipher;
pub mod cli;
pub mod config;
pub mod control;
pub mod dastrie;
pub mod dns;
pub mod dns_tunnel;
pub mod fakeip;
pub mod group;
pub mod h2;
pub mod inbound;
pub mod io_util;
pub mod kcp;
pub mod lua;
/// mKCP's segments: v2ray's KCP wire format, which is not ikcp's (`crate::kcp`).
pub mod mkcp;
pub mod mkcp_conn;
pub mod mmdb;
pub mod mux;
#[cfg(unix)]
pub mod mux_pool;
pub mod mux_session;
pub mod net;
pub mod poller;
pub mod queue;
pub mod quic;
#[cfg(unix)]
pub mod relay_pool;
pub mod rules;
pub mod snappy;
pub mod socks;
pub mod stream;
pub mod tls;
pub mod tun;
pub mod tunnel;
pub mod udp;
pub mod udp_entry;
pub mod udp_packet;
pub mod udp_relay;
pub mod uot;
pub mod usage;
pub mod vless;
pub mod vmess;
pub mod ws;
pub mod xudp;
