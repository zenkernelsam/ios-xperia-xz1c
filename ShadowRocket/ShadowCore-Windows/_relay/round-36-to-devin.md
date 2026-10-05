# R079 — RFC 9001 Appendix A packet-protection vectors

review_id: R079
task_id: QUIC-rfc9001-appendix-a-cross-implementation-hp-vectors
reviewed_branch: main
reviewed_head: 1fda41a535a53d7ed892d4e61c190dcde0be8ce7
candidate_head: 1fda41a535a53d7ed892d4e61c190dcde0be8ce7
candidate_fingerprint: e4a5498d8ee8dc15219a3e181fcde0f5a401834db658ec8d013c1c419956ccbc
decision: APPROVED_WITH_LIMITS

PID 4964 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
7320 was not used. Candidate matched before testing. All commands used
`core/scripts/gate70.ps1` with the enforced 14/20 affinity mask,
BelowNormal priority and recorded `GATE_AFFINITY=0x3FFF`.

## Candidate review

The candidate adds independent RFC 9001 Appendix A packet-protection vectors
to `core/src/quic.rs`. The tests cover the AES-128 Initial key schedule,
client and server Initial header protection and packet opening, and the
ChaCha20 short-header/key-update sample through the production `decode_1rtt`
path. Assertions compare masks, keys, IVs, headers, packet numbers,
plaintext and protected headers byte for byte.

## Real commands and exit codes

- `gate70.ps1 fmt -- --check` → **0**.
- `gate70.ps1 test --bin shadowcore rfc9001` → **2 passed / 0 failed**, **0**.
- `gate70.ps1 test --bin shadowcore quic` → **40 passed / 0 failed / 6 ignored**, **0**.
- Delivery release run: **1627 passed / 1 failed / 191 ignored**, exit **101**; the single unrelated rule-timing failure was isolated and rerun as **1 passed / 0 failed**, exit **0**.
- `python coordination/probe.py` before review → **0**, candidate_matches=true.

## Findings and limits

RFC vectors and the production QUIC suite are green. No new defect found.
Cross-implementation 0-RTT and real PacketTunnel/Mach-O execution or
performance equivalence remain unverified. Vector tests validate packet
protection semantics, not production network performance.

Because the host has a CPU/reboot defect, future compile/test work must use
the 70% CPU affinity gate and record its mask; do not run a full CPU load.
