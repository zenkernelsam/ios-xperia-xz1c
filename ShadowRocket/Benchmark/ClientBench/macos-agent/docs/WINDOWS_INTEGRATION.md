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
- `<name>-tun` → `measurement_class=native_utun_engine` — the engine itself
  owns the utun. Known engines: `scnext-tun` (ShadowCore-Next Darwin utun
  backend), `singbox-tun` (sing-box tun inbound). Root required; engines
  without a tun inbound → `unsupported`/`engine_no_tun_inbound`.
- `ptreplay` / `packettunnel-replay` → `measurement_class=function_replay` —
  pttool maps the decrypted iOS appex and calls leaf functions directly
  (see §4 tests `replay_*`). No root needed. NEVER tunnel throughput.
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

`native_utun_engine` cells additionally carry:

```
engine_name, engine_pid, engine_configures_iface, kernel_iface,
privilege="root", mapper_pid, mapper_exit_code, route_before/after,
ifconfig_exit_code (only when the engine does not self-configure),
route_add_exit_code, utun_bytes_in/out, cleanup{engine_exited,
mapper_exited, utun_removed, route_restored, orphans},
tunnel_traversal_confirmed
```

Traffic: probe → kernel route → **engine-owned utun** → engine stack →
engine's SOCKS5 upstream → local sing-box mapper (`--mapper-port`, default
19090) → route-action `override_address/override_port` → loopback mocks.
Requires sing-box ≥ 1.11 on the Mac. The measured datapath is the engine's
own stack — no `benchrelay` terminator is involved.

`function_replay` cells additionally carry:

```
engine{name="packettunnel-appex", path, sha256, platform="ios-arm64
(decrypted appex, replayed on macOS arm64)"}, replay{va, role,
key_hex_prefix, nonce_hex_prefix, argv_tail}, image_base, image_slide,
rebase_mode="opcode", rebase_fixups, rebase_expected, slots,
bound_symbols, unbound_symbols, loadavg_1m, function_ret,
median_bytes_per_s, cpu_s_per_gib, spread_pct (bench tests),
hwscan_aese_group, hwscan_pmull (hwscan), raw_log="logs/<cid>.pttool.log",
exit_code
```

Test names: `replay_verify` (ret=80 byte-exact AEAD), `replay_detached_verify`,
`replay_afternm_verify` (ret=0), `replay_hwscan`, `replay_bench_16k`,
`replay_bench_1364`, `replay_chacha_bench`.

## 4b. socks_core_throughput rows (sbench --json)

`Benchmark/Archive/ptcall/ipad/sbench.macos` emits merge-contract rows:

```sh
./sbench.macos run --proto shadowsocks --size-mb 64 --runs 3 \
  --conns "1 4 8" --warmup 1 --json out.jsonl \
  --row "scnext|<bin>|-config|sc" --row "xray|xray|run -c|xr" ...
```

`--proto shadowsocks` (default) uses the in-process SIP004 server;
`--proto vless|trojan` spawns a **sing-box protocol server** (plaintext
VLESS/Trojan inbound → direct outbound → client-requested origin) and the
engine templates carry the matching client outbound — Trojan is plaintext
too (no TLS in the measured path). `--uuid` sets the VLESS credential.

Contract row fields emitted: `measurement_class=socks_core_throughput`,
`platform=macos`, `comparison_class=macos-socks-core-throughput`,
`harness{name:"sbench",rev:git}`, `engine{name,sha256,version,cdhash}`,
`path{client_edge:"socks5",tunnel:<proto>,cipher:<cipher|"none">,
outbound_directness:"tunnel"}`, `params{payload_bytes,runs,warmup,
concurrency[]}`, `results[]{concurrency,median_bytes_per_s,
cpu_s_per_gib,spread_pct,ttfb_ms,rounds}`, `window{loadavg_1m,
direct_baseline_bytes_per_s,direct_baseline_by_concurrency,os,arch}`,
`status`/`reason`/`exit_code` — fail rows keep partial `results`.
Validated: `clientbench.external.validate_row` accepts all emitted rows.

Verified on this host (`Benchmark/artifacts-mac/`):

| proto | legacy | scnext | xray | sing-box |
|---|---|---|---|---|
| shadowsocks aes-256-gcm | 730–1166 MB/s | **~1–3 MB/s, repeated EOF — SS path broken, `fail` row kept** | 560–1043 | 625–1163 |
| vless (plaintext) | 1258–1966 | 1155–1345 | 995–1484 | 1059–1452 |
| trojan (plaintext) | 1272–1707 | 830–1313 | 1022–1437 | 1374–1574 |

Baseline `direct` ≈ 2.0–3.0 GB/s per run. scnext's SS failure is an
engine-side interop issue (SIP004 stream EOF), not a harness bug — VLESS
and Trojan paths prove its datapath is healthy.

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
- `native_utun_engine` cells measure a **real engine's own tun datapath**
  (kernel utun opened by the engine process itself, e.g. scnext's smoltcp
  or sing-box's tun inbound), terminated by a loopback mapper — real engine
  PID sampling, real kernel routing. It is NOT `native_packet_tunnel` (no
  NE extension process, no packetFlow) and must stay a distinct class.
  Also distinct from `native_utun`: there the datapath is OUR benchrelay
  engine; here it is the measured engine.
- `socks_core` cells measure spawned core processes — comparable to Windows
  `socks`-class rows only under the same endpoint/payload/concurrency/warmup.
- `function_replay` is component-level evidence of the appex (crypto
  correctnes + leaf-function speed on this CPU) — never merge into any
  tunnel or throughput table.
- `relay_loopback` is an engine self-test — exclude from perf comparisons.
- Never merge macOS rows into a Windows summary table; keep
  `comparison_class` distinct (`macos-ne-packet-tunnel`, `macos-utun-relay`,
  `macos-utun-engine`, `macos-socks-core`, `macos-function-replay`,
  `macos-relay-selftest`).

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
