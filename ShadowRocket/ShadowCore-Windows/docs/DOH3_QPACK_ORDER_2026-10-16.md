# DNS over HTTP/3 QPACK ordering — WIP audit

DNS responses now wait for their blocked QPACK field section before consuming
DATA or FIN. RESET cancels the query and releases its blocked metadata; ready
queries can progress past an unready queue entry. Dynamic sections produce
section acknowledgments and insert-count feedback; static sections do not.

## Contract and implementation

RFC 9204 sections 2.2 and 4.4 govern blocked streams and decoder instructions.
The existing native DLWDoqSocket setup advertises a 4096-byte dynamic table and
100 blocked streams. Windows now enforces that stream count, keeps the original
reconstructed prefix for retries, and bounds pending decoder feedback using the
existing 2000-byte Windows policy. Malformed fields close with 0x200; invalid
encoder instructions close with 0x201.

Request input parses after each 8192-byte read. When a complete HEADERS section
blocks, further reads pause; RESET is checked without consuming body bytes.
FIN waits until header decoding and buffered DATA complete. Resume work stays
on the synchronous socket pump. No extra production lock or thread is added.
After content-length delivery, the remaining QUIC bytes/FIN are drained so its
receive record can retire. This preserves the existing raw DoQ behavior.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-doh3-qpack-red1.json`: 17 existing tests pass, three new tests
  fail. They demonstrate dropped blocked DATA, FIN overtaking HEADERS, and
  blocked metadata surviving a stream failure.
- Intermediate `...doh3-qpack-v1.json` keeps three integration failures: parser
  retries attempted socket reads in a transport-free fixture, and early answer
  delivery left 64 receive records. Resume work now runs on the pump, and the
  existing 64-query retirement regression passes again. No test was removed.
- `h2-receive-doh3-qpack-v3.json`: 23 selected DoQ/DoH3 tests pass. Six new tests
  cover DATA/FIN ordering, cancellation feedback, static/dynamic ACK rules,
  ready-queue progress, and blocked-stream/feedback limits.
- Source `942c3b83dd7f5e5516446f8e85fdf6a5225b03bbb2b299851649af5491e48bda`.
- `doh3-qpack-before-v1`: the previous release fails the independent dynamic
  DNS peer with no section acknowledgment; its exact binary identity is saved.
- Debug `doh3-qpack-v1`: build exit 0 / 19.79 seconds, SHA
  `0e420dad243a3c83dfee5a3264eb590806556a4bca45f4a0f364c59f611eb3fa`.
  All five independent DNS cases pass: blocked recovery, static response,
  blocked RESET cancellation, malformed section (0x200), and encoder capacity
  (0x201). Successful resolution must reach a local echo server and verify its
  reply; negative cases must fail resolution and expose the expected wire event.

Release `doh3-qpack-v1` passed: build/import exit 0 / 216.68 seconds,
12,198,912 bytes, SHA
`5fa73f4b1cc270f39556bf5cddbe6452fcec7d59c1dcb8e8870805956f1986d6`,
no libunwind DLL. All five independent cases pass on release too. Consolidation:
`doh3-qpack-release-v1-assessment.json`. All builds/probes are serial at affinity
0x3fff / BelowNormal / Cargo jobs <=14; source and binary identities remain
stable, and all child processes/worker threads terminate. These results do not
certify the remaining DNS HTTP/3 frame/message state or resource bounds, and
are not a full-suite claim.

## Remaining scope and new evidence

Complete HEADERS payloads are still accumulated before this entry point decodes
them. Incremental field parsing, split-prefix timing, raw borrowed field views,
complete HTTP message rules and streaming control/critical-stream handling are
next. Timeout retirement and early-answer HTTP state also need further review.

Read-only native disassembly `native-doh3-response-v1.txt` and
`native-doh3-length-tail-v1.txt` confirms the original early answer/FIN callbacks.
It also identifies an existing fidelity defect: the content-length callback at
0x1001d0650 checks each decimal step against 65535 before its 16-bit store at
0x1001d079c. The inherited Rust `parse::<u32>() as u16` wraps large values instead.
That is not fixed by this QPACK checkpoint. Original-runtime comparison,
long-run/loss/reordering/256-flow and earlier unrelated failures remain open.
Goal WORKING.
