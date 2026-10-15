# QPACK raw octets and borrowed field views — WIP audit

QPACK table entries now retain original octets instead of UTF-8 replacement
Strings. XHTTP3 validates fields directly through borrowed byte views; plain
and static fields require no per-field heap allocation. This fixes a protocol
error as well as removing copies: a one-byte 0xff value previously became three
UTF-8 bytes and could falsely exceed the peer's dynamic table capacity.

## Contract and implementation

Read-only PacketTunnel evidence:
`../analysis/.ida-mcp/raw/_nghttp3_qpack_decoder_dtable_dynamic_add.10046adfc.c`
uses original rcbuf byte lengths plus 32 to check table capacity, and increments
the referenced name buffer's reference count. RFC 9204 likewise defines entry
size using the original name/value octets, not a Unicode-normalized string.

- The shared decoder stores `(Bytes, Bytes)`. Duplicate/name references share
  existing payload storage; eviction uses original byte lengths.
- A decoded `Field` borrows uncompressed input, static table bytes, or dynamic
  table bytes. Huffman output owns only its required decoding allocation.
  Rust lifetimes prevent fields from outliving the decoder or request buffer.
- XHTTP3 checks the byte view while holding its existing parser state, then
  retains only its message flags/status/length. Neither a field list nor a
  String is needed. The callback receives only the non-200 rejection event.
- Decimal Content-Length and status checks operate directly on ASCII bytes;
  valid non-UTF-8 ordinary values retain their original octets through validation.
- Checked post-base/base arithmetic rejects impossible references rather than
  overflowing. Required Insert Count/field limits and previous QPACK error
  handling remain in effect.
- Other callers retain the complete-block String compatibility API. Its text
  presentation does not mutate the QPACK table or its accounting. Their separate
  request/control state machines are not claimed fixed by this shared change.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-h3-raw-red1.json`: both initial tests fail. Capacity 35 incorrectly
  rejects entry `x: 0xff` (actual size 34). Parsing 1025 plain/static fields
  performs **2050 allocations**, measured by the existing per-thread allocator.
- `h2-receive-h3-raw-v2.json`: five raw-field cases pass. The same 1025-field
  parse now performs **0 allocations**. Raw literal/dynamic values preserve
  0xff, borrowed views retain the original pointers, a duplicate reuses storage,
  Huffman output is correct, and overflowing post-base references return errors.
- Source `ea953ef7202bfd0d5624a78cb159b67c2223afb040e16c5eabb9b92223922e37` passes
  **178 selected tests**: XHTTP3 99, shared H3 4, DoQ 17, HTTP3 backend 20,
  MASQUE 20, Hysteria 18. These are selected checks, not full-suite acceptance.
- Independent quic-go fixture sends capacity 35 and literal entry `x: 0xff`,
  then a dynamic response field referencing it. Prior release `h3-control-v1`
  fails before PONG (`h3-raw-table-before-v1`). Debug `h3-raw-v1` succeeds with
  section ACK, body, response EOF and request FIN.
- Debug also passes large headers, blocked success/reset, valid message length,
  encoder-work flood and invalid decoder feedback. Its SHA is
  `8d5ab527933910cb77c9d294d7a64fbdf5fdeda04fe54821b2aa537b64f9fb8d`;
  build exit 0 / 25.07 seconds. All owned children terminate and identities stay
  stable.

Release `h3-raw-v1` is complete: build/import exit 0, 265.83 seconds,
12,152,832 bytes, SHA
`3b0ebcf62fe1a41451527b142ae5c54b0d8566e38a5b1900f2eee2c6b12d2fa0`,
no libunwind DLL. Twelve independent raw/header/message/control cases pass.
Large-header growth is 319,488 bytes. 64 MiB receive/send recovery grows
692,224 / 299,008 bytes and preserves complete payload/SHA/FIN; six Xray c8
mode/direction cells pass.

Three alternating release pairs use the same executable basename, peer, 8 MiB
ordinary-header workload, affinity and priority. After/before ratios:

| Metric | Pair 1 | Pair 2 | Pair 3 | Median |
| --- | ---: | ---: | ---: | ---: |
| Elapsed time | 0.6435 | 0.6046 | 0.6769 | 0.6435 |
| CPU time | 0.7000 | 0.6667 | 0.8333 | 0.7000 |
| CPU cycles | 0.6330 | 0.5950 | 0.6472 | 0.6330 |

That is about 36% less elapsed time and 37% fewer CPU cycles for this specific
header workload. CPU time is coarsely quantized; all samples are retained.
This does not establish a bulk-payload speedup or original PacketTunnel runtime
parity. `h3-raw-header-pairs-v1-summary.json` and
`h3-raw-release-v1-assessment.json` preserve identities and samples. All owned
processes terminate and source/binary identities remain stable.

## Remaining scope

Native rate limiting, outbound peer field-size enforcement and complete GOAWAY/
retirement still need review. Targeted inspection confirms that the separate
HTTP3 proxy and DNS H3 entry points still have older whole-frame/blocked-header
logic; normal shared-decoder tests do not certify those independent paths.
Long-run/loss/reordering/256-flow checks, earlier intermittent failures/slow
sample and original runtime comparison remain open. Goal WORKING.
