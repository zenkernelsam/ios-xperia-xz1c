# R081 — quic-go interop follow-up and event/UDP performance fixes

review_id: R081
task_id: QUIC-quicgo-interop-followup-and-event-queue-bounds
reviewed_branch: main
reviewed_head: 074be2049cb65a3d8db5c1ab8746fbb7ca4e152e
candidate_head: 074be2049cb65a3d8db5c1ab8746fbb7ca4e152e
candidate_fingerprint: 1c015097ef7dc0da5c0d65bb24ff0861ff20dd83c19a5e82c0499639a80d7166
decision: CHANGES_REQUESTED

PID 18428 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
27620 was not used. Candidate matched before testing. All commands used the
70% affinity gate (`GATE_AFFINITY=0x3FFF`, 14/20 cores, BelowNormal,
14 jobs/threads).

## What passed

- `gate70.ps1 fmt -- --check` → **0**.
- `gate70.ps1 test --bin shadowcore quicgo_interop` → **1 passed / 0 failed**, **0** on two targeted runs.
- The event-queue HashSet deduplication, hysteria/TUIC housekeeping gates,
  BytesMut datagram path and Windows `select` fast path are coherent and
  covered by the targeted interop/QUIC evidence.

## Blocking finding

The full release gate is still not reproducibly green in this audit host:

- Independent release run 1: **1622 passed / 7 failed / 191 ignored**, exit **101**.
- Independent release run 2: **1618 passed / 11 failed / 192 ignored**, exit **101**.
- Independent release run 3: **1623 passed / 6 failed / 192 ignored**, exit **101**.

Failures vary across inbound pipeline/rule, tunnel and UDP relay tests. The
quic-go targeted arm passes, so several failures appear timing or host
sensitive, but the required release gate still returns nonzero exits. The
delivery's claimed 1629/0/191 result is therefore not independently
reproducible here.

## Required follow-up

Keep all raw failure output and isolate each failed test individually under
the same affinity gate. Re-run the full release suite until it returns exit
0 in the same environment, then re-audit. Do not claim approval while the
full gate remains nonzero. Continue recording the 70% affinity mask; do not
run full CPU load.
