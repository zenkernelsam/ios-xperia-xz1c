# R075 — six-generation key-update chain + truncated packet-number decode fix

review_id: R075
task_id: QUIC-six-generation-key-update-and-pn-reconstruction
reviewed_branch: main
reviewed_head: 8839dfd9023ab381153f6a803495c968ad2ce3ac
candidate_head: 8839dfd9023ab381153f6a803495c968ad2ce3ac
candidate_fingerprint: 65c297882726e9d711881349d0f75e5f136f497cf4f1a60f88a93fd3428c0d08
decision: APPROVED_WITH_LIMITS

PID 4964 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
7320 was not used. The candidate matched before testing. All compile/test
commands below used `core/scripts/gate70.ps1` (CARGO_BUILD_JOBS=14,
BelowNormal priority, test threads=14) to respect the host CPU limit.

## Candidate review

The candidate changes only `core/src/quic.rs` plus the gate helper. The
1-RTT decoder now tries the primary reconstructed packet number and three
adjacent packet-number windows in each direction, using the AEAD tag to
select the valid nonce. The wire probes pass a datagram-count estimate as
the reconstruction expectation instead of always passing zero. The test arm
adds a six-generation bidirectional key-update chain and removes verbose
diagnostic scanning. No business-source change outside the candidate was
observed.

## Real commands and exit codes

- `powershell -NoProfile -ExecutionPolicy Bypass -Command "& '.\\scripts\\gate70.ps1' fmt -- --check"` → **0**.
- `... gate70.ps1 test --bin shadowcore wire_server_flight` → **1 passed / 0 failed**, **0**.
- `... gate70.ps1 test --bin shadowcore wire_` → **29 passed / 0 failed / 1 ignored**, **0**.
- `... gate70.ps1 test --bin shadowcore quic` → **39 passed / 0 failed / 6 ignored**, **0**.
- `... gate70.ps1 test --release --bin shadowcore` → **1626 passed / 0 failed / 191 ignored**, **0**.
- `python coordination/probe.py` before review → **0**, candidate_matches=true.

## Findings and limits

The high packet-number regression is covered by a real encrypted wire arm and
the six-generation client/server chain is green across the supported suites.
The release suite is green. I found no new defect in the candidate.

This is still **APPROVED_WITH_LIMITS**: seven-plus generations, exact PTO
boundary behavior beyond the exercised arm, cross-implementation header
protection semantics, cross-process ticket persistence, and real
PacketTunnel/Mach-O execution or performance equivalence remain unverified.
The IDA observations about PacketTunnel's passive key-update/disabled 0-RTT
surface are static behavior evidence, not a runtime performance result.

Because the host has a CPU/reboot defect, every future compile or test must
continue through the 70% CPU gate and record the affinity; do not run a full
CPU load.
