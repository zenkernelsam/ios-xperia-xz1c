//! `DLWJQManager` — the `[Script]` section's `http-request-jq` /
//! `http-response-jq` body transform. The original links the C jq engine:
//! `initWithPattern:` runs `jq_init` + `jq_compile` (a failed compile drops
//! the whole rewrite line — `parseBodyWithString:` returns nil), and
//! `processJSONString:` (0x1001d6430):
//!
//! 1. `jv_parse(body)` — a non-JSON body returns the input untouched.
//! 2. `jq_start` + `jq_next` — only the FIRST output counts.
//! 3. A string output is returned raw (`jv_string_value`, no quotes); any
//!    other kind is re-serialized via `jv_dump_string` (compact JSON).
//! 4. A jq runtime error or an empty output stream also returns the input
//!    untouched.
//!
//! jaq is the pure-Rust jq — same programs compile and evaluate, no C. The
//! compiled filter is not `Send`/`Sync` (Rc-valued), so the program text is
//! what `RewriteAction::Jq` stores; compile happens per execution — the
//! observable contract is identical and this path is rare.

use jaq_core::load::{Arena, File, Loader};
use jaq_core::{unwrap_valr, Compiler, Ctx, Vars};
use jaq_json::Val;

/// `jq_compile` — does the program build a filter? `initWithType:pattern:`
/// drops the action when this fails, so `parse_body_rewrite_line` calls it
/// once to validate.
pub(crate) fn compiles(program: &str) -> bool {
    compile(program).is_ok()
}

/// `processJSONString:` — run `program` on the JSON-parsed `input` and return
/// the first output (string unquoted, other kinds compact-serialized). Any
/// parse/compile/runtime failure — or no output at all — returns `input`.
pub(crate) fn run(program: &str, input: &[u8]) -> Vec<u8> {
    let Ok(filter) = compile(program) else {
        return input.to_vec();
    };
    let Ok(val) = jaq_json::read::parse_single(input) else {
        // `jv_parse` invalid — logged and passed through unchanged.
        return input.to_vec();
    };
    let ctx = Ctx::<jaq_core::data::JustLut<Val>>::new(&filter.lut, Vars::new([]));
    let mut out = filter.id.run((ctx, val)).map(unwrap_valr);
    match out.next() {
        // JV_KIND_STRING — `jv_string_value`, no quotes.
        Some(Ok(Val::TStr(b) | Val::BStr(b))) => (*b).to_vec(),
        // Every other kind — `jv_dump_string` compact serialization.
        Some(Ok(v)) => v.to_string().into_bytes(),
        // `jq_next` invalid/empty — `jv_get_kind` 0 → input unchanged.
        Some(Err(_)) | None => input.to_vec(),
    }
}

fn compile(program: &str) -> Result<jaq_core::Filter<jaq_core::data::JustLut<Val>>, String> {
    let defs = jaq_core::defs()
        .chain(jaq_std::defs())
        .chain(jaq_json::defs());
    let funs = jaq_core::funs()
        .chain(jaq_std::funs())
        .chain(jaq_json::funs());
    let arena = Arena::default();
    let loader = Loader::new(defs);
    let modules = loader
        .load(
            &arena,
            File {
                code: program,
                path: (),
            },
        )
        .map_err(|e| format!("{e:?}"))?;
    Compiler::default()
        .with_funs(funs)
        .compile(modules)
        .map_err(|e| format!("{e:?}"))
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_json_body_is_rewritten_by_the_program() {
        assert_eq!(
            run(".a = 2", br#"{"a":1,"b":"x"}"#),
            br#"{"a":2,"b":"x"}"#.to_vec()
        );
    }

    #[test]
    fn a_string_output_is_unquoted() {
        assert_eq!(run(".b", br#"{"a":1,"b":"x y"}"#), b"x y".to_vec());
    }

    #[test]
    fn non_json_input_passes_through() {
        let body = b"not json at all";
        assert_eq!(run(".a = 2", body), body.to_vec());
    }

    #[test]
    fn a_runtime_error_passes_the_input_through() {
        let body = br#"{"a":1}"#;
        assert_eq!(run(".a + {}", body), body.to_vec());
    }

    #[test]
    fn an_empty_output_stream_passes_the_input_through() {
        let body = br#"{"a":1}"#;
        assert_eq!(run("empty", body), body.to_vec());
    }

    #[test]
    fn only_the_first_output_counts() {
        assert_eq!(run(".a, .b", br#"{"a":1,"b":2}"#), b"1".to_vec());
    }

    #[test]
    fn a_bad_program_does_not_compile() {
        assert!(!compiles("this is | not jq"));
        assert!(compiles(".a + 1"));
    }
}
