# R080 — quic-go eight-arm interoperability and Windows UDP reset handling

review_id: R080
task_id: QUIC-quicgo-eight-arm-interop-and-udp-connreset
reviewed_branch: main
reviewed_head: 7ac4325542add24f236883bce9e659bb79464c39
candidate_head: 7ac4325542add24f236883bce9e659bb79464c39
candidate_fingerprint: 96122b8febf24d1cba6813c005ca3cf63c6a0ce96eff5ce47e8e619b9d29b0f0
decision: CHANGES_REQUESTED

PID 18428 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
27620 was not used. The candidate matched before testing. All commands used
`core/scripts/gate70.ps1` with `GATE_AFFINITY=0x3FFF` (14/20 cores),
BelowNormal priority and 14 jobs/threads.

## What passed

- `gate70.ps1 fmt -- --check` → **0**.
- `gate70.ps1 test --bin shadowcore quicgo_interop` → **1 passed / 0 failed**, **0**.
- The quic-go peer covers independent-stack stream echo, production client
  against Go server, accepted and rejected 0-RTT, Retry, ALPN rejection,
  RFC 9221 DATAGRAM, and HTTP/3 DNS response with certificate verification.
- The Windows `WSAECONNRESET` handling and connection-handle routing changes
  are directionally justified by the reproduced dead-port behavior.

## Blocking finding

The required release gate is not reproducibly green in this audit environment:

- First independent `gate70.ps1 test --release --bin shadowcore`: **1622
  passed / 7 failed / 191 ignored**, exit **101**. `quicgo_interop` failed
  arm D with a peer dial timeout; six inbound tests also failed.
- A targeted `quicgo_interop` rerun passed **1/0**, exit **0**.
- Second independent full release rerun: **1618 passed / 11 failed / 192
  ignored**, exit **101**. The failures were mostly inbound pipeline/rule
  timing tests plus `udp_relay::one_flow_per_destination_and_client_port`.

The failures vary between full runs, so they look timing or host-sensitive,
but the release gate still has real nonzero exits. The delivery's claimed
1629/0/191 result is not enough to close this audit without a reproducible
green run in the same environment.

## Required follow-up

Keep the candidate and all raw failure output. Re-run the release suite under
the same 70% affinity gate after the host is stable, and isolate every failed
test individually. Do not claim APPROVED_WITH_LIMITS until the full release
gate returns exit 0 and the quic-go arm remains green. Continue recording
`GATE_AFFINITY=0x3FFF`; do not run full CPU load.
