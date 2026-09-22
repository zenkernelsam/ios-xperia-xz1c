//! ShadowCore-Legacy's platform seam, as a crate of its own.
//!
//! Two things in this kernel name the OS, and they are the two modules here: `poller` ("wait until
//! one of these handles is ready", with the handle type and the event bits chosen by the target)
//! and `tun` (the L3 device, one backend per platform). Everything above them - the inbound, the
//! backends, the ciphers, the rule engine, the userspace stack and the relay - is
//! platform-independent by construction, and that invariant is what this crate exists to keep: a
//! new platform is a new backend *here*, not a `#[cfg]` block inside the kernel.
//!
//! The kernel re-exports both modules (`pub use shadowcore_platform::{poller, tun};` in its
//! `lib.rs`), so a caller keeps saying `shadowcore_legacy::tun::open` and `crate::poller::poll` -
//! `cli/src/selftest.rs` and the kernel's own tests do exactly that. The code only *lives* here
//! now. `SUPER_HANDOVER.md` §8b-53 records the move, and §8b-45/46/51 the seams it finishes.

// The backends are chosen at compile time, so on any single target most of this is absent; what
// remains (a `from_fd` a mobile frontend needs, the `loopback` device the kernel's own tests use,
// a `Handle` a wait set consumes) is `pub` and used across the crate boundary, which a plain
// `cargo build` of *this* crate cannot see. Keeping a real one visible is worth the attribute,
// exactly as the kernel's `lib.rs` does for its own foundation-ahead-of-users.
#![allow(dead_code)]

pub mod poller;
pub mod tun;
