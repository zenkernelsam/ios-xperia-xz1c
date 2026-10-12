# R085 audit — Shadowsocks outbound batching repair

review_id: R085
task_id: shadowcore-next-ss-outbound-regression-after-macos-r51
reviewed_branch: main
reviewed_head: a5f8db975151e15636aee1d0a7a486290b35c74b
candidate_head: a5f8db975151e15636aee1d0a7a486290b35c74b
candidate_fingerprint: 0eed41be6b4e521e310aeedc4af75fd8e5d48cab31e4cc9ddef82a79dd16fc5d
decision: APPROVED_WITH_LIMITS

## PID and scope

PID 24372 was read first and confirmed as the ShadowCore Devin terminal. ClientBench PID 12384 was not used. ShadowCore-Legacy and analysis remained read-only. No business source was edited by this audit.

## Evidence reviewed

Mac R51 reported scnext Shadowsocks at roughly 1–3 MB/s with repeated EOF/fail rows while VLESS/Trojan were healthy. The candidate changes only `core/src/backend/ss.rs` plus coordination status: batch writes across the existing 16,383-byte record cap, drain multiple decoded records per read, and raise the transport fill buffer to 64 KiB. Nonce order, salt direction, record cap, queue/backpressure, and EOF ordering remain unchanged.

Windows reproduction did not reproduce the Mac collapse in the production-shaped 3x64 MiB download: ShadowCore 180–209 MB/s, sing-box 204–235 MB/s, xray 209–235 MB/s, direct 504–819 MB/s, all curl exits 0. This is a valid boundary: the Windows result supports the batching divergence but does not prove the Mac symptom is fixed.

## Commands and real exit codes

- Corrected gate invocation `gate70.ps1 fmt -- --check`: exit **0**; initial malformed PowerShell invocation with positional-argument error was not treated as a passing check.
- `gate70.ps1 test --release --bin shadowcore backend::ss::`: exit **0**, 22 passed / 0 failed / 9 ignored.
- Independently rerun under 14/20 affinity and BelowNormal: `cargo test --release --bin shadowcore ss_downloads_a_full_body_through_a_sing_box_node -- --ignored --nocapture --test-threads=14`: exit **0**, 1 passed; 8 MiB served and received byte-exact, 258.1 MB/s, finished 120.24 s.
- Delivery record: `check --tests` exit 0; real-peer ignored download exit 0; candidate `handoff.py ready`/probe matched.

## Regression coverage

- One-shot 66,532-byte write consumes the complete buffer and the scripted peer decrypts every byte plus EOF.
- Four maximum records fill one read buffer byte-exactly.
- 8 MiB deterministic `pipe` and `poll_pipe` bulk paths preserve both directions and EOF counters.
- Real sing-box finite-origin download preserves all 8 MiB and clean EOF.

## Limits and required follow-up

This is **APPROVED_WITH_LIMITS**. The Mac-specific failure was not reproduced on Windows; Mac R51 must be rerun before claiming the original 1–3 MB/s/EOF symptom is cured. The Windows test also showed sing-box bulk-echo teardown behavior that is peer semantics, not a product regression. Keep the 70% CPU gate for all future builds/tests, preserve raw logs, and do not claim PacketTunnel performance equivalence.
