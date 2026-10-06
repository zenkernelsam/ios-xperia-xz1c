# macOS arm64 / PacketTunnel / ClientBench handover

This is the handover for the next Mac session. It describes work and gates; it does not claim that the original PacketTunnel is runnable on macOS.

## Evidence already present

- `33c5fe46`: Swift macOS agent, unsigned `NEPacketTunnelProvider` bundle, preflight gates, provider PID/resource sampling, and ClientBench-compatible artifacts.
- `88d82a96`: real kernel `utun` + root userspace `PacketRelay`, recorded as `measurement_class=native_utun`; 9/9 cells passed with route restoration.
- `6e7e476c`: `MASTER-MAP.md` and the class/protocol/entry-shape rules.
- `b4e58611`: Windows test wait-loop backoff; unrelated to macOS NE availability.

The original decrypted `PacketTunnel` is an iOS-only appex. macOS can measure its pure function layer through `pttool` as `function_replay`, but this does not measure a tunnel. A real `native_packet_tunnel` result requires a signed macOS provider bundle, matching NetworkExtension entitlement, provisioning profile, user approval, and a confirmed provider extension PID.

## Tomorrow's Mac sequence

1. Use an Apple Silicon Mac or an arm64 macOS VM. Record macOS version, VM type, host CPU, memory, and whether root/utun access is available. Do not treat x86_64 macOS or a Linux VM as arm64 evidence.
2. Read `Benchmark/ClientBench/macos-agent/README.md` and `docs/WINDOWS_INTEGRATION.md`. Run `make` with the repository Makefile. Record every command and real exit code.
3. Run `benchagent prepare`. Keep all failed gates in the artifact. If signing, entitlement, profile, AMFI, or user approval fails, emit `unavailable` and stop the NE path; do not invent numbers.
4. If a valid development identity/profile exists, sign the host and appex with the supplied entitlements, install/approve the VPN configuration, then run `start`, `health`, `run`, `stats`, `artifact`, and `stop`.
5. Accept a `native_packet_tunnel` cell only when the provider extension PID is real, provider CPU/RSS samples exist, packets or endpoint hits prove traversal, and teardown restores routes, utun state, processes, and ports.
6. Run `native_utun` separately when root is available. It is a real kernel-utun userspace terminator and must remain `measurement_class=native_utun`; it is never renamed to `native_packet_tunnel`.
7. Run `pttool` only as `measurement_class=function_replay`. Preserve the appex identity, VA, key/nonce provenance, rebase mode, bound symbols, hardware scan, raw samples, and exit code. Do not call this end-to-end PacketTunnel throughput.
8. For `native_utun_engine`, compare only engines that really support tun mode, on the same utun, test prefix, origin, payload, concurrency, warmup, timed runs, and cleanup window. Snapshot routes before/after every cell and never alter the default route.

## Merge gates

Do not delete `Benchmark/Archive` or merge its measurements until ClientBench can:

- ingest `socks_core_throughput` JSON rows and preserve `measurement_class`, `platform`, `engine` identity, `path`, `window`, and real `exit_code`;
- keep `socks_core`, `socks_core_throughput`, `native_utun`, `native_utun_engine`, `native_packet_tunnel`, and `function_replay` in separate comparison classes;
- preserve `function_replay` conclusions and the cross-harness/A-B limitations in ClientBench docs;
- produce at least three real-engine nonzero throughput rows for both VLESS and Trojan, with direct baselines and protocol traversal proof;
- classify unavailable/unsupported/failed protocol cells honestly.

The original PacketTunnel's end-to-end performance remains an iOS real-device task. A Mac arm64 VM can validate the agent, native utun path, and supported Mac engines; it cannot turn the iOS appex into a macOS provider.

## Required artifact fields

Every Mac run must retain `manifest.json`, `cells.jsonl`, `summary.json`, `summary.csv`, `failures.json`, raw process samples, redacted logs, engine SHA-256/CDHash/source revision, machine/VM identity, route snapshots, and real command exit codes. Keep artifacts outside `/tmp` so a VM reboot does not erase evidence.

All builds, tests, and measurements on the Windows host remain capped at about 70% CPU. Mac measurements must also record a bounded host/VM load window; never compare a loaded run with an idle run.
