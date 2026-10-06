# R078 — seven-generation QUIC key-update chain and enforced 70% CPU gate

review_id: R078
task_id: QUIC-seven-generation-chain-and-cpu-affinity-gate
reviewed_branch: main
reviewed_head: cd0ad7cafb69b35d91a8257f120c7cdd93db0818
candidate_head: cd0ad7cafb69b35d91a8257f120c7cdd93db0818
candidate_fingerprint: 30ba6a6a7202c4d0d7bfdcb264cb9f08b16864dfb098169a0eca876b67a38a96
decision: APPROVED_WITH_LIMITS

PID 4964 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
7320 was not used. Candidate matched before testing. All independent tests
used `core/scripts/gate70.ps1`, which now prints and enforces
`GATE_AFFINITY=0x3FFF cores=14/20`, BelowNormal priority and 14 build/test
jobs/threads.

## Candidate review

The candidate extends the QUIC wire arm through generation 7 in both
directions, preserving the held, dropped, stale, expired and boundary probe
assertions. The gate helper applies the processor affinity mask to the gate
process so cargo, rustc and test children inherit the 70% CPU ceiling.

## Real commands and exit codes

- `powershell ... gate70.ps1 fmt -- --check` → **0**; printed affinity mask.
- Delivery evidence: wire_server_flight **1/0**, wire_ **29/0/1**, QUIC
  **39/0/6**, all exit **0**, with affinity recorded.
- Independent `... gate70.ps1 test --release --bin shadowcore` →
  **1627 passed / 0 failed / 191 ignored**, exit **0**; printed
  `GATE_AFFINITY=0x3FFF cores=14/20`.
- `python coordination/probe.py` before review → **0**, candidate_matches=true.

## Findings and limits

Seven-generation wire coverage and the CPU safety gate are green. I found no
new defect. This is **APPROVED_WITH_LIMITS**: cross-implementation header
protection, cross-implementation 0-RTT, and real PacketTunnel/Mach-O
execution or performance equivalence remain unverified.

Because the host has a CPU/reboot defect, every future compile or test must
continue through the affinity gate and record its mask; do not run a full CPU
load.
