# macos-agent — macOS PacketTunnel benchmark agent for ClientBench

Real lifecycle control of a `NEPacketTunnelProvider` via
`NETunnelProviderManager` / `startVPNTunnel` / `stopVPNTunnel`, plus SOCKS5
benchmark cells for proxy cores that genuinely run on macOS. Emits
ClientBench-compatible artifacts (`manifest.json`, `cells.jsonl`,
`summary.json`, `summary.csv`, `failures.json`, per-cell process records,
redacted logs).

**Honesty contract**: a cell only reports `pass` when traffic was
demonstrably carried (endpoint hit counters, route/utun evidence, provider
packet counters). Anything that cannot run on this host emits
`unavailable`/`unsupported` with the real command exit codes — never
fabricated numbers.

## Layout

```
Sources/
  BenchAgent/     CLI + dispatcher (main.swift, Agent.swift, NEController.swift,
                  CellRunner.swift, Probes.swift, Socks.swift, Preflight.swift,
                  ProcessRunner.swift, ResourceSampler.swift, BenchMocks.swift,
                  ArtifactWriter.swift, Util.swift, bridge.h)
  BenchTunnel/    provider appex (main.swift → NSExtensionMain,
                  BenchTunnelProvider.swift)
  PacketEngine/   shared raw-IPv4 codec + relay (IPPacket.swift, PacketRelay.swift)
                  — used by the appex AND the in-process relaytest harness
  CShim/          proc_pidinfo/proc_pid_rusage/PID-listing C bridge
plists/           app + appex Info.plist
entitlements/     app.plist (vpn.api+networkextension), appex.plist (networkextension)
spike/            retained evidence of the AMFI/provisioning experiments
Makefile          swiftc-only build (no xcodebuild / Xcode project needed)
```

Filename mapping to the handover's suggested layout:
`NEController.swift` = `Sources/BenchAgent/NEController.swift`;
`PacketTunnelAdapter.swift` = `CellRunner.runTunnelCell` + `Probes.swift`
(.tunnel transport) + `PacketEngine`; `ArtifactWriter.swift` and
`ResourceSampler.swift` exist under `Sources/BenchAgent/`.

## Build

```sh
cd Benchmark/ClientBench/macos-agent
make            # benchagent CLI + unsigned BenchTunnel.appex + .app wrapper
```

Signing (requires an Apple Development identity + provisioning profile that
covers `com.apple.developer.networking.*` — restricted entitlements are NOT
satisfiable by adhoc or self-signed signatures; verified empirically — AMFI
exec-kills the process with "No matching profile found", code -413):

```sh
make sign IDENTITY="Apple Development: you@example.com (TEAMID)"
# then place embedded.provisionprofile inside the appex Contents/
```

## Commands (JSON stdout contract)

| command | purpose |
|---|---|
| `prepare` | run all availability gates; if structural gates pass, attempt `saveToPreferences` (real VPN-consent path) |
| `start` | configure + `startVPNTunnel`; reports `extension_pid`, new utun interfaces |
| `health` | manager status + live extension metrics |
| `run --plan plan.json` | execute a benchmark plan → writes artifacts |
| `stop` | `stopVPNTunnel` + `removeFromPreferences` |
| `stats` | machine info + live extension sample |
| `artifact --run-id <id>` | list artifact files + sha256 (for fetch verification) |
| `relaytest` | in-process PacketRelay loopback self-test (no NE needed) |

Exit code is the JSON `exit_code` field: 0 ok, 2 runtime/config error,
3 timeout, 64 usage.

## Measurement classes

| `measurement_class` | meaning |
|---|---|
| `native_packet_tunnel` | BenchTunnel NE provider via NETunnelProviderManager — the class ClientBench's `platform=macos` requirement is about |
| `native_utun` | **root-owned kernel utun + userspace terminator** (`benchrelay` running `PacketRelay` on a real utun fd) — real kernel datapath, but NO NE extension process; needs `sudo`. Never claim it as `native_packet_tunnel`. |
| `socks_core` | spawned proxy core (shadowcore-legacy, shadowcore-next rust, …) probed through its SOCKS5 listener |
| `relay_loopback` | PacketRelay driven by synthetic packets in-process — engine self-test only, NOT an NE measurement |

`benchrelay` is the terminator daemon: `PF_SYSTEM/SYSPROTO_CONTROL` →
`com.apple.net.utun_control` with `sc_unit=0` (kernel picks `utunN`), then
reads/writes raw IPv4 packets with the 4-byte network-order AF prefix.
It serves `RelayStats` JSON on a loopback stats port. Requires root —
the agent itself must run under `sudo` (or an osascript admin shell) for
`native_utun` cells; without root they report `unavailable` /
`privilege_required`.

## Plan file (for `run`)

```json
{
  "run_id": "macos-bench-001",
  "cores": ["shadowcore-legacy", "scnext", "benchtunnel", "utunrelay", "relay-harness"],
  "tests": ["http_fetch", "tcp_echo", "udp_echo"],
  "warmups": 1, "attempts": 2,
  "socks_ports": {"shadowcore-legacy": 11081, "scnext": 11083},
  "configs": {"shadowcore-legacy": "…/sc-legacy.json", "scnext": "…/scnext.json"}
}
```

CLI also accepts `--core name=/path/to/binary`, `--core-socks name=port`,
`--relay-map <json>` (endpoint map for benchrelay; a default
203.0.113.x→127.0.0.1 map is generated per run) and `--relay-stats-port`.
`--core utunrelay=/path/to/benchrelay` overrides the terminator binary
(default `./build/benchrelay`).

## Traffic topology (native_utun cells)

- `benchrelay` (root) opens a kernel `utunN` via `utun_control` and runs
  `PacketRelay` on it — the same relay engine the NE provider uses, but
  attached to the utun fd instead of `packetFlow`.
- Agent runs `ifconfig utunN 192.0.2.2 192.0.2.1 up` +
  `route -n add -net 203.0.113.0/24 -interface utunN`. **Default route is
  never touched**; only TEST-NET-3 gets a scoped route.
- Same probes as the NE cells, same traversal proofs, plus
  `kernel_iface`, `terminator_pid`, `privilege=root`,
  `ifconfig_exit_code`, `route_add_exit_code`, and relay-side
  `provider_stats` fetched over its loopback stats port.
- Teardown = SIGTERM to `benchrelay`; fd close makes the kernel remove
  `utunN` and its routes automatically. Verified via `cleanup.utun_removed`
  / `cleanup.route_restored`.

## Traffic topology (native_packet_tunnel cells)

- Provider sets tunnel addr `192.0.2.2`, remote `192.0.2.1`,
  included route `203.0.113.0/24` (TEST-NET-3, unreachable by default).
- Endpoint map delivered via `providerConfiguration`: `203.0.113.80:80`→
  `127.0.0.1:18080` (HTTP origin), `…:18081`→TCP echo, `…:18082`→UDP echo.
- The agent then opens plain sockets to `203.0.113.x`; the kernel routes them
  via the NE utun interface, `packetFlow` delivers raw IP to the provider,
  `PacketRelay` terminates the flow into the loopback mock.
- Proof of traversal recorded per cell: `route_before`/`route_after`
  (`route -n get`), `utun_interfaces_new`, `utun_bytes_*` deltas
  (getifaddrs counters), `provider_stats` (packets_in/out via
  `handleAppMessage`), and `endpoint_hits` (mock counters keyed by
  `X-Bench-Cell` token).

## Current status on this host (macOS 15.6.1, arm64, SIP off, no Apple dev account)

- `benchagent`, `PacketRelay`, mocks, SOCKS probes: working.
- `relaytest`: PASS (UDP echo through relay + mock round-trip verified).
- `native_packet_tunnel` cells: **unavailable** — gates `provider_ne_entitlement`
  / `provider_provisioning` fail (unsigned appex; no provisioning profile;
  no dev identity). Proven empirically in `spike/spike-*.log`.
- `native_utun` cells: **PASSING under root** — verified 9/9 cells
  (http_fetch/tcp_echo/udp_echo × warmup+attempts) on run
  `artifacts/macos-utun-003`: kernel `utun4` created via `utun_control`,
  TCP SYN→SYN-ACK and UDP echo traversed the kernel datapath to loopback
  mocks, `endpoint_hits=1` on http_fetch, teardown ~55ms, exit_code 0,
  `utun_removed`/`route_restored` true every cell, leak scan clean.
  Without root the cell reports `unavailable`/`privilege_required`.
  This is the honest fallback while NE signing is blocked — it is NOT
  `native_packet_tunnel` (no NE extension process; terminator is our
  root `benchrelay` daemon).
- SOCKS cores verified runnable: `shadowcore-legacy` (rust, socks5;
  UDP ASSOCIATE unsupported → reply code 7), `scnext` (rust Windows core;
  UDP ASSOCIATE works).

## What unlocks `native_packet_tunnel`

Any ONE of: (a) an Apple Developer account → `make sign` + provisioning
profile; (b) `amfi_get_out_of_my_way=1` boot-arg + reboot (SIP already off)
which skips profile validation on this dev machine; (c) an existing signed
packet-tunnel appex to point the agent at.
