//! ShadowCore-Legacy: the kernel, as a library.
//!
//! This crate is the kernel: the inbound, the backends, the ciphers, the rule engine, the DNS/fake-IP
//! device, the TUN stack and the relay, plus the application layer (`app`) that turns a parsed
//! configuration into a running tunnel. Nothing here reads `argv`, writes to stdout or calls `exit`:
//! a frontend owns all of that, which is what lets this be linked by a platform whose frontend is a
//! system framework rather than a process.
//!
//! The frontends are other crates in this workspace - `cli/` is the one that ships today - and that
//! is the point of the shape (it is the shape v2ray-core, Xray-core, sing-box and mihomo all have:
//! the thing a platform links does not contain a command line): a second platform adds an adapter,
//! and a second frontend adds a member. Before `lib.rs` existed the whole program was one binary
//! crate, and before the `cli` crate existed the kernel's own inventory still contained a command
//! line, so anything else - a Windows frontend, an iOS framework, a benchmark harness that wanted to
//! call the kernel directly - had to either copy it or drive the binary through its command line.
//! `SUPER_HANDOVER.md` §8b-45 and §8b-52 record what was done about that.
//!
//! Where the platform boundary is: `poller` for readiness and `tun` for the device, both of which
//! now live in the `shadowcore-platform` member and are re-exported below, plus `io_util`'s stream
//! trait for the socket handle and the `#[cfg]` gates beside them. Everything above those is
//! platform-independent by construction, and the modules that are only meaningful on unix
//! (`mux_pool`, `relay_pool`) say so in their declarations below - the kernel itself no longer
//! contains a line that names the OS (`SUPER_HANDOVER.md` §8b-53). Where nothing here writes: a line
//! the kernel decides at run time is a [`log::Note`] handed to a sink the frontend installed, which
//! is how "nothing here writes to stdout" stays true (`SUPER_HANDOVER.md` §8b-54).

// The foundation is built ahead of its users: the cipher dispatch helpers, the
// serial queue and its timer, the pool's statistics and the host-app entry
// points all land in F1-F9 and are covered by their tests, but the layers that
// call them in the binary arrive with U2-U8. Allowing dead code here keeps a
// *real* one visible; delete this attribute once those layers are wired.
#![allow(dead_code)]

pub mod app;
pub mod backend;
pub mod buf;
pub mod cipher;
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
pub mod kcp_crypt;
pub mod log;
pub mod lua;
/// mKCP's segments: v2ray's KCP wire format, which is not ikcp's (`crate::kcp`).
pub mod mkcp;
pub mod mkcp_conn;
/// KCP's forward error correction: the Reed-Solomon layer kcp-go wraps around the segments, and the
/// engine's `FEC`/`ReedSolomon` under `-[DLWKcpSession update:length:]`.
pub mod mkcp_fec;
/// mKCP's header obfuscation: the fake protocol header (`srtp`, `utp`, `wechat-video`, `dtls`,
/// `wireguard`) every datagram is wrapped in, which is the engine's `DLWMkcpObfs` family.
pub mod mkcp_obfs;
pub mod mmdb;
pub mod mux;
#[cfg(unix)]
pub mod mux_pool;
pub mod mux_session;
pub mod net;
pub mod queue;
pub mod quic;
#[cfg(unix)]
pub mod relay_pool;
pub mod rules;
pub mod snappy;
/// Snell's record layer: the AEAD framing under a Snell tunnel (v4 and v5), which is not Shadowsocks'
/// (`cipher::ss`) even though both are chunked AEAD records.
pub mod snell;
/// Snell v6's records in the two modes that do not shape (`unshaped` and `unsafe-raw`), which are
/// v5's primitives under a wider length field - not the `default` mode's profile.
pub mod snell_v6;
/// Snell v6's shaped profile: the values both ends derive from the pre-shared key alone (BLAKE2b over
/// Surge's own seed, then a SplitMix64 PRF under seven namespaces).
pub mod snell_v6_profile;
/// Snell v6's `default` mode: `snell_v6`'s records with `snell_v6_profile`'s shaping on top - the salt
/// block, the per-record prefix, the padding, and the byte swap between the padding and the payload.
pub mod snell_v6_shaped;
pub mod socks;
pub mod stream;
pub mod tls;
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

// The platform seam, re-exported from the member that owns it: `poller` (readiness) and `tun` (the
// device) are the only two modules that name the OS, and they live in `shadowcore-platform`. They
// are named here so `crate::poller` / `crate::tun` - and `shadowcore_legacy::tun` from a frontend -
// are unchanged, which is what makes this a move rather than a rewrite at 40+ call sites. Adding a
// platform is a new backend in that crate; the kernel gains no `#[cfg]` for it.
pub use shadowcore_platform::{poller, tun};
