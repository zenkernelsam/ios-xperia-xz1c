# H3 response message state — WIP audit

XHTTP3 now validates response message order and framing separately from QPACK.
DATA before the initial HEADERS, DATA after trailers, and additional HEADERS
after trailers are connection errors (0x105). Malformed response headers and
Content-Length mismatches reset the affected request stream (0x10e), preserving
other members on the same physical socket.

## Reference contract

Read-only PacketTunnel corpus under `../analysis/.ida-mcp/raw`:

- `_nghttp3_stream_transit_rx_http_state.10046ddc0.c`: response header/body/trailer
  states and invalid sequence rejection.
- `_nghttp3_http_on_header.100464c4c.c`: response `:status`, pseudo-header ordering,
  duplicates, uppercase and connection-specific fields, Content-Length parsing.
- `_nghttp3_http_on_response_headers.10046542c.c`: mandatory response status.
- `_nghttp3_http_on_remote_end_stream.1004654ac.c`: body length and terminal state.
- `_nghttp3_check_header_value.1004655d0.c`: value character and edge-whitespace
  validation.
- `_nghttp3_strerror.1004641b4.c`: distinguishes MALFORMED_HTTP_HEADER (-105),
  REMOVE_HTTP_HEADER (-106), and MALFORMED_HTTP_MESSAGING (-107).
- `_nghttp3_conn_on_headers.10046310c.c`: consumes/removes -106 fields without
  invoking the application field callback; propagates -105 failures.

RFC 9114 §§4.1–4.3 defines frame ordering, malformed messages, and the corresponding
application errors. The exact original wrapper's error-code mapping is not
claimed independently proven on the original runtime.

Native compatibility is explicit: duplicate Content-Length is rejected even
when equal; trailer Content-Length is removed rather than changing framing;
TE: trailers is accepted case-insensitively; malformed ordinary fields on the
REMOVE_HTTP_HEADER path are consumed and not delivered to the callback.
Empty/invalid ordinary names still count as preceding ordinary fields for
pseudo-header order. Uppercase names remain an error. Native three-digit status
parsing accepts 100–999 except 101; the original XHTTP callback immediately
closes every non-200 response, which remains the application policy. This is
not a claim that generic HTTP clients should use that XHTTP-specific policy.

## Implementation

`core/src/xhttp3/message.rs` contains a bounded incremental response state:
phase, status, ordinary-field marker, Content-Length, and body byte count. It
retains no additional header list and adds no receive mutex or thread.

Field checks run during the existing QPACK field step. A malformed message is
marked once and queues one request reset; its parser stops consuming further
input. The pump emits RESET_STREAM/STOP_SENDING with H3_MESSAGE_ERROR and releases
request/QPACK/send accounting through the normal cancellation path. Earlier
valid body data stays available before the error. A clean response FIN still
preserves the independent upload.

Frame length is checked against Content-Length before delivering that DATA
frame. FIN checks the final byte count after the existing partial-frame check.
Length overflow, invalid decimal values, missing/duplicate/wrong-order pseudo
headers, connection-specific fields and trailing pseudo headers are covered.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-h3-message-red1.json`: old source passes the valid length/trailer
  test but fails four new negative groups (1 pass / 4 failures).
- `h3-message-v2-xhttp3.json`: 83 pass / 1 fail. The existing response-FIN/upload
  fixture injected FIN without first supplying response HEADERS. It now supplies
  a valid QPACK `:status: 200` field section; its original upload, accounting,
  flush and lifetime assertions remain intact.
- `h3-message-v4-xhttp3.json`: 85 XHTTP3 passes, one historical ignored test.
  `h2-receive-h3-message-v4.json`: ten targeted message checks pass, including
  a healthy second member sharing the malformed member's socket, idempotent
  stream rejection, native field removal and preserved valid-body prefix.
- Current source:
  `f029d6cc5dddfe7350f16567354d0d4000381191e619bf54b37f26b04d239af1`.
- Independent quic-go/qpack fixture: prior release `h3-header-v1` delivers PONG
  despite missing `:status` (`h3-message-missing-status-before-v1`), and PONGleak
  when DATA follows trailers (`h3-message-trailer-data-before-v1`). Both fail
  their expected application-byte assertions and are preserved.
- Debug `h3-message-v1` (source `13e45a93…`) passes ten independent wire cases:
  missing/duplicate status, uppercase names, short/long length, valid length and
  trailer, DATA before HEADERS, DATA after trailers, pseudo header in trailer,
  and FIN without HEADERS. The peer observes 0x105 connection closes or 0x10e
  stream resets as applicable, with valid prefixes preserved. This intermediate
  debug source predates the final native REMOVE_HTTP_HEADER compatibility change.
  Debug SHA: `d3cfa09a8f8068f634aa9c1afca29bf30465d0be125e81006be3d79e358d3cb9`.

Final-source release `h3-message-v1` is complete: build/import exit 0,
271.49 seconds, 12,146,176 bytes, SHA
`ef9f322adc2a43b821c819b56c64f3a29148cfa108995629aad3ebad8927cbf2`,
no libunwind DLL. Eleven message cases pass, including native ordinary-field
removal. Three head/QPACK checks pass; large-header growth is 319,488 bytes.
64 MiB receive/send recovery grows 659,456 / 258,048 bytes and verifies full
payload/SHA/FIN; six Xray c8 mode/direction cells pass.

The first receive probe failed before protocol interaction: peer.log records
UDP 5355 bind denied. The harness had selected only a free TCP port. A helper
now verifies both transports; the same executable passes the fresh-label rerun.
The original failed record is preserved and classified in
`h3-message-release-v1-assessment.json`. This identified infrastructure failure
does not explain or waive any earlier Hysteria/VLESS intermittent failures.
All owned processes are terminal and source/binary identities remain stable.
Builds/tests/probes remain serialized, affinity 0x3fff / BelowNormal / Cargo
jobs <=14 on the 20-logical-CPU host.

## Remaining scope

Control and critical-stream lifecycle, bounded incremental uni input/native
encoder-work guard, byte-preserving non-UTF-8 QPACK fields and complete retirement
still need work. Long-run/loss/reordering/256-flow checks, earlier intermittent
timeouts/slow sample and original runtime comparison remain open. Do not infer
overall acceptance from this scoped state-machine milestone. Goal WORKING.
