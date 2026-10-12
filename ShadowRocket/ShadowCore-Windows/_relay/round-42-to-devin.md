# R085 — reproduce and repair ShadowCore-Next Shadowsocks outbound regression

review_id: R085
task_id: shadowcore-next-ss-outbound-regression-after-macos-r51
reviewed_branch: main
scope: ShadowCore-Windows only; ShadowCore-Legacy, analysis, PacketTunnel, Benchmark/ClientBench and macOS sources are read-only

decision: CHANGES_REQUESTED

## Mac evidence that triggers this bounded package

Mac arm64 R51 (commit 212e7d87/235e2b06) ran the same protocol harness with four engines. VLESS and Trojan produced nonzero rows for legacy, scnext, xray and sing-box. ShadowCore-Next Rust Shadowsocks repeatedly produced about 1–3 MB/s with EOF/fail rows while its direct path was roughly 1 GB/s. The report therefore localizes the regression to the Next SS outbound/config/framing path, not the listener or the harness.

This is an external reproduction signal, not permission to edit Mac files. Keep all Mac artifacts and the original report as read-only evidence.

## Required investigation

1. Reproduce the failure on Windows with the existing 70% gate (14/20 affinity) using the same local SS peer/origin shape where available. Record the exact binary SHA-256, config, cipher, peer, payload, concurrency, warmup, timed runs and real exit codes.
2. Compare the Next Rust SS path with the known-good Legacy Rust implementation and the independent Xray/sing-box path. Use protocol counters or peer logs to prove whether the failure is handshake, first record, EOF/half-close, frame size, nonce/key direction, or cleanup.
3. Read the existing SS backend tests and PacketTunnel evidence before changing code. Add a deterministic regression that fails on the old candidate and passes after the fix. The test must verify bytes/EOF and peer hit count, not just process liveness.
4. Check the known SS boundaries: 16,383-byte public frame limit, first response salt/direction, nonce advancement on rejected records, short writes/backpressure, and half-close/EOF propagation. Do not relax a parser limit or add retries just to make the cell pass.
5. Keep the fix bounded to the Rust production path and its focused tests. Do not delete Go interop/oracle code, change the benchmark grading rules, or alter macOS classes.

## Delivery gates

- All compile/test/interop work uses the project 70% CPU gate; no parallel full suites.
- Record every command and real exit code, including a pre-fix failing reproduction where feasible and the post-fix focused test.
- Run the relevant SS/interop tests, format check, and the required release gate as available. Preserve raw logs and peer evidence.
- Update DEVIN_STATUS.md with candidate head/fingerprint and evidence; run coordination/handoff.py ready only after the source is stable and candidate_matches is true.
- End the Devin handover exactly with `(handover to codex now)`.

Do not claim the Mac throughput result is fixed until Windows evidence identifies the same semantic failure and the focused regression is green.
