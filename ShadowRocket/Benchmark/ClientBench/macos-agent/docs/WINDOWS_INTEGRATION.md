# Windows ClientBench ↔ macos-agent integration

How the Windows side drives the macOS PacketTunnel agent and ingests its
artifacts. Everything below is already implemented; the only blocker for
`native_packet_tunnel` cells is signing/provisioning on the target Mac.

## 1. What the Mac provides

`Benchmark/ClientBench/macos-agent/` builds with plain `swiftc` (CLT suffices,
no Xcode project): `make` produces

```
build/benchagent                      — agent CLI (JSON in/out)
build/BenchTunnel.appex               — unsigned provider appex
build/BenchAgent.app/…/PlugIns/       — host bundle (appex + agent)
```

Signing step (when a dev identity + profile exist):

```sh
make sign IDENTITY="Apple Development: … (TEAMID)"
# place embedded.provisionprofile inside BenchTunnel.appex/Contents/
```

Without that step the agent still runs — `prepare` reports which gates failed
and `native_packet_tunnel` cells are emitted as `unavailable`.

## 2. How ClientBench drives it

Two deployment modes; pick one:

- **Same-host**: run `benchagent` locally (current dev setup).
- **Remote over SSH**: Windows runs `ssh mac-host 'benchagent <cmd> …'`,
  then `scp -r artifacts/<run_id>` back. SSH is only a transport — the JSON
  contract below is the interface.

Every invocation prints exactly one JSON object to stdout:

```json
{"ok":true,"command":"health","exit_code":0,"platform":"macos","ts":"…", ...}
```

`exit_code`: 0 ok, 2 runtime/config error, 3 timeout, 64 usage.

### Command → ClientBench phase mapping

| ClientBench phase | agent command | notes |
|---|---|---|
| environment check | `prepare` | returns `gates[]` — each gate has `name, pass, required, detail, command, exit_code`; non-empty `blocker` ⇒ tunnel cells must be `unavailable` |
| bring-up | `start` | returns `extension_pid`, `utun_new[]`, `start_exit_code` |
| liveness | `health` | manager status + live extension rss/threads |
| measurement | `run --plan <file>` | executes cells, writes the whole artifact dir |
| teardown | `stop` | `stopVPNTunnel` + `removeFromPreferences`, reports `status_after` |
| diagnostics | `stats` | ad-hoc extension/process sampling |
| fetch | `artifact --run-id <id>` | returns `files{relpath: sha256}` for integrity check after scp |
| self-check | `relaytest` | PacketRelay engine test, no NE required |

### Minimal remote sequence

```sh
ssh mac 'cd …/macos-agent && make'
ssh mac 'benchagent prepare --appex …/BenchTunnel.appex'         # check gates
ssh mac 'benchagent run --plan plan.json --artifacts ./artifacts \
         --core shadowcore-legacy=/path/shadowcore --core-socks shadowcore-legacy=11081'
scp -r mac:artifacts/<run_id> .                                 # pull artifacts
ssh mac 'benchagent artifact --run-id <id>'                     # sha256 manifest
ssh mac 'benchagent stop'                                       # cleanup if needed
```

## 3. Run plan format (`--plan`)

```json
{
  "run_id": "macos-bench-001",
  "cores": ["shadowcore-legacy", "scnext", "benchtunnel", "relay-harness"],
  "tests": ["http_fetch", "tcp_echo", "udp_echo", "tunnel_start"],
  "warmups": 1, "attempts": 2,
  "socks_ports": {"shadowcore-legacy": 11081, "scnext": 11083},
  "configs":   {"shadowcore-legacy": "…/sc-legacy.json", "scnext": "…/scnext.json"}
}
```

- `benchtunnel` → `measurement_class=native_packet_tunnel` (NE path)
- `utunrelay` → `measurement_class=native_utun` (root kernel-utun + userspace
  terminator; NO entitlement needed — run agent under `sudo`)
- `relay-harness` → `relay_loopback` (engine self-test)
- anything else → `socks_core` (spawned proxy process via `--core name=path`)

## 4. Artifact layout (ClientBench-compatible)

```
artifacts/<run_id>/
  manifest.json      schema_version=1, tool_version="0.1.0-macos",
                     host machine info, full preflight gate results, plan copy
  cells.jsonl        one JSON object per cell/attempt
  summary.json       status_counts, per_core_status, per-(core,proto,test) groups
                     with median/p95/min/max for connect_ms,ttfb_ms,
                     total_cpu_ms,peak_rss_bytes
  summary.csv        same column set as the Windows runner
  failures.json      non-pass cells bucketed by (core,node,test,status,error_class)
  processes/<cid>.json  raw per-sample RSS/CPU/threads series (extension cells)
  logs/              per-cell core stdout/stderr + agent logs (redacted)
  configs-redacted/  (reserved)
  work/              (reserved)
```

### Cell fields (superset of the Windows schema)

Every cell carries:

```
run_id, cell_id, core, node_id, node_protocol, test, attempt, warmup,
platform="macos", measurement_class, comparison_class, status,
error_class, started_at, concurrency,
spawn_ms, startup_ms, socks_ready_ms, connect_ms, ttfb_ms,
probe_duration_ms, duration_ms, bytes, http_status,
total_cpu_ms, peak_rss_bytes, steady_rss_bytes, idle_rss_bytes,
thread_count, raw_sample_count,
endpoint_hits, mock_counters, exit_code, teardown_ms,
orphan_process_count, all_descendants_exited, cleanup{…},
measurement_limitation, detail
```

`native_packet_tunnel` cells additionally carry:

```
extension_pid, prepare_ms, prepare_exit_code, start_exit_code,
stop_exit_code, route_before, route_after, utun_interfaces_new,
utun_bytes_in, utun_bytes_out, provider_stats{packets_in,packets_out,…},
tunnel_traversal_confirmed, preflight_gates[]  (on blocked cells)
```

`native_utun` cells additionally carry:

```
terminator_pid, kernel_iface, privilege="root", spawn_ms,
ifconfig_exit_code, route_add_exit_code, route_before, route_after,
utun_bytes_in, utun_bytes_out, provider_stats{packets_in,packets_out,…},
cleanup{terminator_exited,utun_removed,route_restored,orphans},
tunnel_traversal_confirmed
```

and, when the agent isn't root, `unavailable`/`privilege_required` +
`privilege="root-required"`.

## 5. Status semantics — identical to Windows ClientBench

`pass`, `fail`, `timeout`, `unsupported`, `unavailable`,
`not_proxy_confirmed` (probe answered but route/hit counters prove it did
NOT cross the tunnel — must never count as pass).

**Comparison rules**:
- Only cells with `platform=macos AND measurement_class=native_packet_tunnel`
  measure the real NE provider process (extension PID, sampled CPU/RSS).
- `native_utun` cells measure a **userspace terminator** on a real kernel
  utun — the datapath is genuine (kernel routing, real IP packets, real
  utun byte counters) but there is **no NE extension process**. It is the
  closest honest approximation of `native_packet_tunnel` while NE signing
  is blocked, and MUST be kept as a distinct class. Never report it as,
  or merge it into, a `native_packet_tunnel` row.
- `socks_core` cells measure spawned core processes — comparable to Windows
  `socks`-class rows only under the same endpoint/payload/concurrency/warmup.
- `relay_loopback` is an engine self-test — exclude from perf comparisons.
- Never merge macOS rows into a Windows summary table; keep
  `comparison_class` distinct (`macos-ne-packet-tunnel`, `macos-utun-relay`,
  `macos-socks-core`, `macos-relay-selftest`).

## 6. Evidence required before claiming equivalence

A `native_packet_tunnel` cell may claim "provider measured" only when ALL of:
- `extension_pid` set and `cleanup.extension_exited==true`
- `route_after` starts with `utun` and `utun_interfaces_new` non-empty
- `endpoint_hits>0` (http_fetch) or provider `packets_in/out` deltas > 0
- `provider_stats` returned by `handleAppMessage` (live provider XPC)
- `status=="pass"`

Anything else is evidence of the harness working, not of the tunnel.

## 7. Provisioning blocker (this host)

No Apple dev account/profile → restricted entitlements cannot validate →
AMFI exec-kills entitled binaries. Evidence in `spike/`:
`spike-run3.log` (adhoc → "Restricted entitlements not validated"),
`spike-run4.log` (self-signed → "No matching profile found", -413).
Unblocks with an Apple Development identity + profile (`make sign`), or
`amfi_get_out_of_my_way` boot-arg + reboot, or an existing signed appex.
