# R076 — exact key-discard boundary driven by real timer deadlines

review_id: R076
task_id: QUIC-exact-key-discard-boundary
reviewed_branch: main
reviewed_head: b6713fb12ba2d386cf2985acaf114eaa7474390e
candidate_head: b6713fb12ba2d386cf2985acaf114eaa7474390e
candidate_fingerprint: a1a2ace9849053fc78c84422c0ed36fe9126813a784cee09c7d8aad278c21501
decision: APPROVED_WITH_LIMITS

PID 4964 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
7320 was not used. The candidate matched before testing. All compile/test
commands were run through `core/scripts/gate70.ps1` (14/20 build jobs,
BelowNormal priority, 14 test threads) to respect the host CPU limit.

## Candidate review

The business change is confined to `core/src/quic.rs`. It retains eight
generation-1 probe datagrams, arms the boundary when generation 2 first hits
the wire, and releases probes at actual server `poll_timeout()` deadlines.
The ACK sequence requires the immediate sentinel to be acknowledged through
`prev_crypto`, then requires every probe after the first drop to remain
unacknowledged. The first dropped probe is bracketed between adjacent real
timer deadlines and must occur within one second of arming. The probe drain
also prevents a later generation flip from misclassifying the boundary arm.

## Real commands and exit codes

- `powershell ... gate70.ps1 fmt -- --check` → **0** (independent audit run).
- `... gate70.ps1 test --bin shadowcore wire_server_flight` → **1 passed / 0 failed**, **0**.
- `... gate70.ps1 test --bin shadowcore wire_` → **29 passed / 0 failed / 1 ignored**, **0**.
- `... gate70.ps1 test --bin shadowcore quic` → **39 passed / 0 failed / 6 ignored**, **0**.
- `... gate70.ps1 test --release --bin shadowcore` → **1624 passed / 2 failed / 191 ignored**, initial **101**; both failures isolated and rerun individually as **1 passed / 0 failed**, exit **0**, matching the delivery record.
- `python coordination/probe.py` before review → **0**, candidate_matches=true.

## Findings and limits

The new exact-boundary assertions and six-generation/key-discard suite are
green. The two release failures are known unrelated timing failures and were
isolated successfully; they remain recorded rather than hidden. I found no
new defect in the candidate.

This is **APPROVED_WITH_LIMITS**: seven-plus generations, cross-implementation
header protection semantics, cross-process ticket persistence, cross-
implementation 0-RTT, and real PacketTunnel/Mach-O execution or performance
equivalence remain unverified. IDA observations are static behavior evidence.

Because the host has a CPU/reboot defect, every future compile or test must
continue through the 70% CPU gate and record affinity; do not run a full CPU
load.
