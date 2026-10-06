# ClientBench R50 task assignment

Owner: ClientBench Devin terminal (PID confirmed separately). Scope: `Benchmark/ClientBench` and its coordination artifacts only. Do not touch ShadowCore-Windows, ShadowCore-Legacy, analysis, PacketTunnel, or destructive Git history.

## Tonight's Windows package

Implement and test the Windows-side merge contract from `Benchmark/Archive/MERGE-with-ClientBench.md` and `MASTER-MAP.md`, without pretending to run macOS or the original iOS appex.

1. Add a narrow importer/ArtifactWriter path for line-oriented `socks_core_throughput` JSON. Preserve `platform`, `measurement_class`, `comparison_class`, `harness`, `engine` identity (version/SHA-256/CDHash/source revision when supplied), `path`, `params`, `results`, `window`, and real `exit_code`.
2. Make `summary.csv` and `summary.json` filter/group by `measurement_class`; never rank or aggregate across `socks_core`, `socks_core_throughput`, `native_utun`, `native_utun_engine`, `native_packet_tunnel`, and `function_replay`.
3. Add schema tests for valid rows, missing identity, nonzero exit, unsupported/unavailable rows, redaction, and cross-class exclusion. Keep raw JSONL rows unchanged except normal schema normalization.
4. Build a capability matrix for direct, SS, VLESS, VMess, and Trojan across ShadowCore, Xray, and sing-box using existing adapters. Do not run a protocol cell unless the selected engine config is valid. If no real peer or traversal counter exists, emit `unsupported` or `unavailable` with a reason.
5. Prepare the protocol-run plan for VLESS and Trojan: direct baseline, same endpoint/payload/concurrency, warmup plus at least 3 timed runs, protocol-specific hit/fingerprint proof, and a reverse check where stopping the peer must fail the cell. Do not label a fallback/direct path as protocol throughput.
6. Add documentation that macOS `native_packet_tunnel` and `function_replay` are separate classes. Reference `MACOS_NEXT_HANDOVER.md`; do not copy or delete `Benchmark/Archive` yet.

## Hard gates

- Stop source changes before delivery. Run the relevant real pytest/selftest/schema commands under the project 70% CPU cap (14/20 affinity on the Windows host); no parallel full suites.
- Record commands, real exit codes, artifact paths, and unsupported/unavailable reasons.
- Do not change existing Windows baseline semantics or reclassify the four known selftest failures.
- Run `python coordination/handoff.py ready`, set `READY_FOR_REVIEW`, candidate head/fingerprint, and `feedback_seen` only after tests pass.
- Update `TEST_REPORT.md`/`LIMITATIONS.md` only with facts from this package.
- End the Devin response exactly with `(handover to codex now)`.
