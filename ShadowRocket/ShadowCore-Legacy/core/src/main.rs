//! The binary: a frontend, and nothing else.
//!
//! Everything it does happens in the library - `shadowcore_legacy::cli::main`, which reads the
//! arguments, loads the configuration and runs the kernel. The file is this small on purpose: it is
//! the seam a second frontend replaces (a GUI, an iOS framework, a benchmark harness), and the one
//! place a platform that cannot start a process at all does not need.

fn main() {
    shadowcore_legacy::cli::main();
}
