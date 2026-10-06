# ClientBench

Subscription-driven multi-core proxy client benchmark for Windows.
Drives **ShadowCore-Windows**, **Xray-core** and **sing-box** through the
*same* normalized node set, the *same* local SOCKS5 inbound shape, the
*same* endpoint and the *same* process-supervision rules — then writes
raw, machine-readable cells instead of a single winner score.

This is an independent test harness. It does **not** modify, patch or
"optimize around" any core. Core binaries are supplied via CLI flags.

## Scope (L0–L7 implemented)

Implemented: subscription pipeline → adapters → SOCKS5 inbound →

- **L0** spawn / SOCKS readiness / auth / auth-negative / teardown +
  negative cells (garbage config, held port)
- **L1** HTTP fetch over SOCKS5 (+ direct & runner controls)
- **L2** DNS: local resolve, UDP direct, DNS-over-SOCKS-UDP,
  DNS-over-SOCKS-TCP, NXDOMAIN, timeout/retry
- **L3** HTTP battery: CONNECT / HEAD / GET / 1 MiB / reuse /
  keep-alive / half-close / redirect / chunked / conn-close
- **L4** speedtest-go v1.8.3 through `--proxy socks5://` +
  `--custom-url` mock — proxy use *mechanically confirmed* by endpoint
  hit counts and a dead-proxy negative control
- **L5** controlled throughput: warmup + timed runs, down/up/duplex,
  configurable size & concurrency, normalized CPU/RSS metrics
- **L6** SOCKS5 UDP ASSOCIATE: echo sizes, sequenced burst
  (loss/dup/reorder), honest QUIC-unavailable cell
- **L7** soak: periodic traffic, reconnect/error counts, resource peaks

Not implemented (deliberately, see LIMITATIONS.md): QUIC endpoint,
composite scores, cross-time/cross-GEO aggregation.

## Layout

```
clientbench/
  subscription/   sources → fetch → decode → uri/clash/sing-box parsers
                  → normalize → dedup → classify
  cores/          adapter contract + shadowcore/xray/sing-box + matrix
  proc/           port pool, Job-Object supervisor, psutil sampler
  probes/         l0..l7 cells: dns_wire, http_raw, l2/l3/l4/l5/l6/l7
  mock/           http_origin, fake_core, ss_peer, dns_server, udp_echo,
                  speedtest_server, ss_udp (real SIP022 UDP forwarder)
  runner.py       schedule, cells, exit code
  session.py      per-cell process lifecycle
  artifacts.py    manifest/nodes/cells.jsonl/summary/failures/logs
tests/            135 offline tests + 3 integration tests
docs/samples/     real sample cells + redacted configs + process record
```

## Requirements

- Windows, Python ≥3.10, `psutil`, `PyYAML` (tests also use `pytest`
  and `cryptography` — only for the mock SS-UDP forwarder).
- Core binaries — paths supplied at run time, nothing is copied in.
- Optional: `speedtest-go.exe` for L4 (e.g.
  `ShadowCore-Windows\.tools\peers\speedtest-go-1.8.3-windows-amd64\`).

```bash
pip install -r requirements.txt
```

## Subscription credentials

URLs come only from `--subscription-url`, `SUBSCRIPTION_URL`, or
`--secrets-file secrets.local.json` (`{"subscription_urls": [...]}` —
the file is git-ignored). URLs, node passwords, UUIDs and generated
SOCKS credentials are registered in a `Redactor`; every artifact is
scrubbed and then *scanned* — a leak ends the run with exit code 4.

## Commands

```bash
# parse + inventory only (offline fixture)
python -m clientbench inventory --subscription-file tests/fixtures/sample-sub.b64 --out artifacts/inv1

# full harness against real cores + a user endpoint
python -m clientbench run \
  --subscription-file my-sub.txt \
  --shadowcore-bin ...\shadowcore.exe \
  --xray-bin       ...\xray.exe \
  --sing-box-bin   ...\sing-box.exe \
  --l1-url https://example.com/ip --l1-expect '"origin"' \
  --l1-attempts 3 --out artifacts/run1

# fully local E2E (mock origin/DNS/UDP/speedtest + SS peer + UDP forwarder)
python -m clientbench selftest \
  --shadowcore-bin ...\shadowcore.exe --xray-bin ...\xray.exe \
  --sing-box-bin   ...\sing-box.exe   --ss-peer-bin ...\ss_server.exe \
  --speedtest-bin  ...\speedtest-go.exe --tests all

# all levels against real cores, controlled local endpoints
python -m clientbench run --tests all \
  --subscription-file my-sub.txt \
  --shadowcore-bin ... --xray-bin ... --sing-box-bin ... \
  --origin-url http://127.0.0.1:PORT \
  --mock-dns --mock-udp --mock-speedtest --speedtest-bin ...\speedtest-go.exe \
  --l5-runs 7 --l5-concurrency 1,4,8 --l5-directions down,up,duplex \
  --l7-seconds 60 --out artifacts/run2

# launchability precheck — reports missing DLLs + a --core-path hint
python -m clientbench doctor \
  --shadowcore-bin ...\shadowcore.exe --xray-bin ...\xray.exe

# a core that needs runtime DLLs from a toolchain dir — the PATH
# augmentation is recorded in manifest.cores[*].env_path_extra
python -m clientbench selftest --tests all \
  --shadowcore-bin ...\shadowcore.exe --core-path ...\llvm-mingw\bin ...

# protocol capability matrix — config validity + declared peers only,
# no protocol traffic is run
python -m clientbench capability-matrix \
  --shadowcore-bin ...\shadowcore.exe --xray-bin ...\xray.exe \
  --sing-box-bin ...\sing-box.exe \
  --peer ss=127.0.0.1:8388 --out artifacts/capability

# ingest external throughput rows (merge contract §4: sbench --json)
python -m clientbench import-throughput \
  --file docs/samples/socks_core_throughput.sample.jsonl \
  --out artifacts/import1            # fresh run dir
python -m clientbench import-throughput --file rows.jsonl \
  --into artifacts/<run_id>          # append + regenerate summaries

# tests
python -m pytest tests -m "not integration"   # offline
python -m pytest tests -m integration         # needs real binaries
```

## Exit codes

| code | meaning |
|---|---|
| 0 | all cells pass/unsupported/unavailable (neither is a failure) |
| 1 | at least one cell `fail` or `timeout` |
| 2 | usage error |
| 4 | secret detected in artifacts (run aborted) |

## Artifacts (`artifacts/<run_id>/`)

`manifest.json` · `subscriptions.json` · `nodes.json` · `cells.jsonl` ·
`summary.csv` · `summary.json` · `failures.json` · `configs-redacted/` ·
`logs/` · `processes/` · `work/` (per-cell scratch, deleted after use)

Every cell carries `measurement_class`. Locally produced cells are
`socks_core` (functional). Imported throughput rows stay
`socks_core_throughput`; `native_utun`, `native_utun_engine`,
`native_packet_tunnel`, and `function_replay` are separate classes that
are never ranked or aggregated across — `summary.json` exposes
`per_measurement_class` and `measurement_classes`, and `summary.csv` can
be filtered by the `measurement_class` column. See
`docs/PROTOCOL-RUN-PLAN.md` and `MACOS_NEXT_HANDOVER.md`.

Every cell carries the full spec schema — including `root_pid`,
`descendant_pids`, `startup_ms`, `socks_ready_ms`, `teardown_ms`,
`user/kernel/total_cpu_ms`, `cpu_seconds_per_gib`, idle/steady/peak RSS,
`peak_private_bytes`, `thread_count`, `handle_count`,
`connection_count`, `orphan_process_count`, `all_descendants_exited`,
`measurement_limitation`, `comparison_class`.
See `docs/samples/` for real rows.

## Honesty rules built into the harness

- Unsupported/unparseable protocols become `unsupported` cells —
  never silently dropped.
- A metric the OS won't give is `null` + a `measurement_limitation`
  string, never a fabricated 0.
- Negative cells (garbage config, held port) run per core; their
  results are real behaviour differences and are recorded as such.
- `direct` (core → freedom/direct outbound) and `runner` (no core at
  all) control cells travel the same schedule as real cells.
- Order is seeded-randomized (`--seed`) and recorded in the manifest.
- RFC1928 reply 7 (`command not supported`) maps to `unsupported`, not
  `fail` — e.g. Xray's SOCKS5 inbound has no UDP ASSOCIATE.
- L4 never claims proxy use it can't prove: zero endpoint hits on a
  "successful" run marks the cell `not_proxy_confirmed`; a dead-proxy
  control runs once per run (`l4_proxy_verify`).
- The mock SS peer for UDP is a *real* SIP022 forwarder
  (`mock/ss_udp.py`) — tunneled datagrams reach the embedded target, so
  DNS-over-SS-UDP gets genuine answers, not echoes.

## Reviewer cheat-sheet

| conclusion | evidence |
|---|---|
| `FUNCTIONAL_COMPATIBLE` | l0_listen/l0_auth/l1_http pass cells per core, same node |
| `MEASURED_WINDOWS_BASELINE` | process records + cell resource fields |
| `COMPARABLE_TO_XRAY_OR_SING_BOX` | same `node_hash` + `endpoint` + attempt counts |
| `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` | no same-host PacketTunnel raw data exists |
