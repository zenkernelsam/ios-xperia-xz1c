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
| `socks_core` | spawned proxy core (shadowcore-legacy, shadowcore-next rust, …) probed through its SOCKS5 listener |
| `relay_loopback` | PacketRelay driven by synthetic packets in-process — engine self-test only, NOT an NE measurement |

## Plan file (for `run`)

```json
{
  "run_id": "macos-bench-001",
  "cores": ["shadowcore-legacy", "scnext", "benchtunnel", "relay-harness"],
  "tests": ["http_fetch", "tcp_echo", "udp_echo"],
  "warmups": 1, "attempts": 2,
  "socks_ports": {"shadowcore-legacy": 11081, "scnext": 11083},
  "configs": {"shadowcore-legacy": "…/sc-legacy.json", "scnext": "…/scnext.json"}
}
```

CLI also accepts `--core name=/path/to/binary` and `--core-socks name=port`.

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
- SOCKS cores verified runnable: `shadowcore-legacy` (rust, socks5;
  UDP ASSOCIATE unsupported → reply code 7), `scnext` (rust Windows core;
  UDP ASSOCIATE works).

## What unlocks `native_packet_tunnel`

Any ONE of: (a) an Apple Developer account → `make sign` + provisioning
profile; (b) `amfi_get_out_of_my_way=1` boot-arg + reboot (SIP already off)
which skips profile validation on this dev machine; (c) an existing signed
packet-tunnel appex to point the agent at.
