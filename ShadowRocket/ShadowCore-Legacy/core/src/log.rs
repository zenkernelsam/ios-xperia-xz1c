//! Where the kernel says a line, and who decides where it goes.
//!
//! The kernel does not write to a process's stdout or stderr - `lib.rs` says so at the top, and this
//! module is how that stays true while the kernel still has things to say at run time. A line is a
//! [`Note`] handed to a sink the *frontend* installed, because a frontend whose output is `os_log`,
//! a ring buffer or a UI pane is exactly the caller that cannot intercept a `println!`.
//!
//! There are two carriers, and the split is deliberate rather than one thing done twice:
//!
//! - **Startup lines** go to a parameter (`app::start`'s `log: &mut dyn FnMut(Note)`). They are
//!   decided synchronously on the caller's own thread, and a caller often wants to keep them locally
//!   - the tests do, which is what a parameter, rather than a global, makes possible.
//! - **Run-time lines** - a refusal for one connection, a relay trace, a script's `print` - are
//!   decided on worker threads that outlive any borrow of that closure, so they go to a process-wide
//!   sink installed once with [`install`].
//!
//! With no sink installed the lines are dropped. That is the only honest default for a library: a
//! process that wants them installs one, which is what the command line does at startup. This is the
//! seam F1 ("日志基建") asked for; `SUPER_HANDOVER.md` §8b-54 records it.

use std::sync::OnceLock;

/// Whether a line is something that happened or something that went wrong without stopping the run.
///
/// The command line routes the two to stdout and stderr respectively; a frontend is free to route
/// them anywhere, which is the whole reason the level travels with the line instead of being folded
/// into the text.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Level {
    Info,
    Warning,
}

/// One line the kernel decided, for a frontend to log where it logs.
#[derive(Clone, Debug, PartialEq, Eq)]
pub struct Note {
    pub level: Level,
    /// The line as it should read, indentation and any `[tag]` prefix included.
    pub text: String,
}

impl Note {
    pub(crate) fn info(text: impl Into<String>) -> Note {
        Note {
            level: Level::Info,
            text: text.into(),
        }
    }

    pub(crate) fn warning(text: impl Into<String>) -> Note {
        Note {
            level: Level::Warning,
            text: text.into(),
        }
    }
}

/// The run-time sink, installed once. `None` (the default) drops every run-time line.
type Sink = Box<dyn Fn(Note) + Send + Sync + 'static>;
static SINK: OnceLock<Sink> = OnceLock::new();

/// Install the process-wide sink for run-time lines; the first call wins, later ones are ignored.
///
/// "First wins" rather than "last wins" so a frontend cannot silently replace a sink another part of
/// the same process installed: a second install is a shape to look at, not to honor.
pub fn install(f: impl Fn(Note) + Send + Sync + 'static) {
    let _ = SINK.set(Box::new(f));
}

/// Hand one line to the installed sink, or drop it when none is installed. Lock-free: this runs on
/// the relay's per-pass path.
pub fn emit(note: Note) {
    if let Some(sink) = SINK.get() {
        sink(note);
    }
}

/// Emit an informational run-time line.
pub fn info(text: impl Into<String>) {
    emit(Note::info(text));
}

/// Emit a warning run-time line.
pub fn warn(text: impl Into<String>) {
    emit(Note::warning(text));
}

#[cfg(test)]
mod tests {
    use super::*;
    use std::sync::atomic::{AtomicBool, Ordering};

    /// A line reaches the installed sink. The sink is looked up by the line it carries rather than by
    /// a count, because it is process-wide and another test's lines may pass through it too.
    #[test]
    fn a_runtime_line_reaches_an_installed_sink() {
        static SEEN: AtomicBool = AtomicBool::new(false);
        install(|note| {
            if note.text.contains("marker-3a9f2c") {
                assert_eq!(note.level, Level::Warning);
                SEEN.store(true, Ordering::SeqCst);
            }
        });
        warn("marker-3a9f2c");
        assert!(SEEN.load(Ordering::SeqCst), "the sink saw the marker");
    }

    /// The two constructors keep the level they name - the vocabulary `app` re-exports.
    #[test]
    fn a_note_carries_the_level_it_was_built_with() {
        assert_eq!(Note::info("x").level, Level::Info);
        assert_eq!(Note::warning("x").level, Level::Warning);
    }
}
