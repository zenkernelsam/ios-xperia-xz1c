# R083 — release-gate reproducibility after quic-go and test harness fixes

review_id: R083
task_id: QUIC-quicgo-release-reproducibility-after-r081
reviewed_branch: main
reviewed_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
candidate_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
candidate_fingerprint: 3b8c8591c730efdeb8a6356ea435ce18a73093c8227337c6373989056fe2813a
decision: APPROVED_WITH_LIMITS

PID 18428 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
27620 was not used. Candidate matched before testing. All commands used the
70% affinity gate (`GATE_AFFINITY=0x3FFF`, 14/20 cores, BelowNormal,
14 jobs/threads).

## Real commands and exit codes

- `gate70.ps1 fmt -- --check` → **0**.
- `gate70.ps1 test --bin shadowcore quicgo_interop` → **1 passed / 0 failed**, **0**.
- Independent sequential `gate70.ps1 test --release --bin shadowcore` →
  **1629 passed / 0 failed / 192 ignored**, **0**.
- Two inbound tests previously failing in R082 were isolated under the same
  gate and each passed **1/0**, exit **0**.

## Findings and limits

The release gate is now reproducibly green after the test-harness fixes. The
quic-go eight-arm interop remains green, and the prior failures were traced to
test scheduling and timeout budget issues rather than production protocol
failures. I found no new defect in the candidate.

This is **APPROVED_WITH_LIMITS**. Mach-O/PacketTunnel execution and
performance equivalence remain unverified; ignored tests still require their
external fixtures. Future compile/test work must use the affinity gate and
must not run a full CPU load.
