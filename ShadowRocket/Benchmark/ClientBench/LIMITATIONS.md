# Known limitations — read before quoting results

## Scope limits

- L0–L7 probes exist and are exercised end-to-end **on loopback**.
  Loopback numbers calibrate the harness and expose behaviour
  differences; they are not Internet performance.
- A pass means "the measured chain works", not "performance is good".
  Cross-core throughput claims need ≥7 timed runs per matrix point on a
  quiet machine — `--l5-runs 7` is the intended real-benchmark default.
- `PACKETTUNNEL_PERFORMANCE_UNVERIFIED` — no same-machine, same-
  endpoint, same-payload, same-concurrency PacketTunnel raw data
  exists. Static/IDA shape evidence is a separate evidence class and
  proves nothing about CPU/RSS/throughput.

## Measurement limits (recorded per cell)

- `sampler_overhead_not_subtracted` — runner-side sampling cost is
  measured by the `runner` control class but not subtracted from
  core CPU.
- Short-lived cells may get very few samples (interval 150 ms);
  `steady_rss_bytes` can be null. Honest null > fake number.
- `connection_count` needs per-process `net_connections()`; if the OS
  denies it the field is null and `net_connections` appears in
  `sampler_limitations`.
- `cpu_seconds_per_gib` is computed only when bytes > 0.
- Process spawn timing includes Python-side file setup; treat
  `startup_ms` as "runner-observed spawn", not core-internal init.
- Sampler polls at intervals — spikes between polls are invisible.
- **Loopback path attribution**: on 127.0.0.1 a core may route a UDP
  datagram through the tunnel or fall back to direct — both arrive at
  the mock from a loopback socket and cannot be distinguished at the
  endpoint. The SS-UDP forwarder's packet counters are the ground truth
  for "traffic really crossed the tunnel" (asserted in integration
  tests; counters are in the test log, not the cell).
- **speedtest-go**: `--proxy` covers HTTP-mode ping/download/upload
  only. TCP ping mode and ICMP packet-loss bypass it; `packet_loss` is
  recorded null + `packet_loss_unavailable_through_proxy`.
- **DNS-over-UDP honesty**: response cells require the QR bit + rcode
  rules, so an echo-only path produces `dns_not_a_response`, never a
  false "resolved". `l2_timeout_retry` counts *attempts that timed
  out* — a pass asserts the resolver stayed quiet, not that it worked.

## Core-specific observations (measured, not inferred)

- **shadowcore**: `l0_auth` shows `auth_offered_noauth_selected` and
  `l0_auth_neg` shows `auth_bypass` — the kernel intentionally skips
  SOCKS auth on loopback (inbound/mod.rs). Recorded as limitation
  `inbound_auth_not_enforced_for_loopback`; both cells PASS because
  behaviour matches the declared adapter contract.
- **shadowcore**: `l0_neg_config` measured `exit_0_on_bad_config` —
  the core exits 0 on a garbage config (silent ignore), unlike
  xray (`run -test` → 23) and sing-box (`check` → 1).
- **shadowcore**: `l0_neg_port` measured `bind_retry_loop_or_hang` —
  with the port held, the process stayed alive ≥4 s instead of
  exiting (xray exits -1, sing-box exits 1).
- **xray**: SOCKS5 inbound answers UDP ASSOCIATE with reply 7
  (`command_not_supported`) — every assoc-based cell
  (`l2_dns_udp_socks`, `l2_nxdomain`, `l2_timeout_retry`,
  `l6_udp_echo`, `l6_udp_burst`) is `unsupported`/`unsupported_by_core`.
  TCP path (CONNECT, DNS-over-TCP, L3/L5/L7) unaffected.
- **sing-box**: `l3_halfclose` fails — after the client's write-side
  shutdown sing-box tears the connection down instead of delivering
  the pending response (xray and shadowcore pass the same probe).
- **sing-box**: `l5_throughput` failed once in Round-7 at the
  `duplex`/`concurrency=4` matrix point — `ok_connections=3` of 4,
  `socks_reply_error` on one of four simultaneous SOCKS CONNECTs —
  and passed on the Round-8 through Round-49 repeats (all 48 l5
  cells each round, including CPU-capped runs). Confirmed
  timing-sensitive, not a stable behaviour difference; the R7
  failure cell remains recorded raw.
- **shadowcore**: `l3_halfclose` is a contention-sensitive flake —
  passes at 20 cores (R3–R11) and at 14 cores (R13, R15, R16, R18,
  R19, R20, R21, R22, R26–R41, R43–R47, R49), but
  fails at ~5 cores (R12), at 14 cores
  (R14, R17, R23, R24, R25 — R23–R25 consecutive — R42 and R48,
  each after multi-round pass streaks), and
  once in the R2
  runtime-recovered env (`detail=half_close_response_received`).
  Failure probability rises with CPU contention but is non-zero
  even at 70% CPU — neither a stable regression nor a guaranteed
  pass. All outcomes are recorded raw.
- **sing-box/shadowcore**: full L2–L6 through the SS tunnel pass with
  the real SIP022 forwarder, including NXDOMAIN and timeout semantics.

## Environment observations on the dev machine

- **Host instability**: the machine has BSOD-rebooted several times
  under load; all test work since Round-12 is capped at ~70% CPU.
  Rounds measured under tighter constraints (e.g. an inherited
  ~5-core affinity) are marked in TEST_REPORT — throughput cells
  remain calibration data, not Internet performance.
- Loopback SYN to an unbound port may be **dropped** (timeout), not
  RST-refused — `connect_timeout` and `connect_refused` are both
  honest "unreachable" classes here.
- `shadowcore.exe` needs its runtime DLLs resolvable. The earlier
  gnullvm build imported `libunwind.dll` (absent from PATH → exit
  `0xC0000135` STATUS_DLL_NOT_FOUND); the build in the tree since
  2026-10-04 02:00:19 (sha256 `45e24b09…`) imports only system DLLs
  and launches natively — `env_path_extra` no longer appears in the
  manifest. `CoreAdapter.preflight()` still detects loader failures
  (`core_unlaunchable` + `missing_dlls`), the manifest would mark
  `cores.shadowcore.launchable=false`, and every scheduled cell for
  an unlaunchable core is `status="unavailable"` — a first-class
  status that is neither `pass` nor `fail`. Should a future build
  regress to a missing runtime, `--core-path <dir>` prepends a dir to
  each core's PATH (recorded as `env_path_extra` in the manifest —
  never silent), and `clientbench doctor` prints the exact
  suggestion.
- `ss_server.exe` password is fixed (`shadowcore-interop`); it is a
  fixture credential, still redacted like any other.
- `SsUdpForwarder` (mock) needs the `cryptography` package; absent →
  tunneled-UDP fixture cells degrade honestly.

## Fairness caveats

- SOCKS auth differs *by design*: xray/sing-box enforce user/pass,
  ShadowCore doesn't on loopback. Greeting paths therefore differ —
  don't compare `l0_auth` latency across cores.
- `direct` cells measure core+SOCKS overhead without remote factors;
  `runner` cells measure the harness itself; neither proves proxy
  correctness end-to-end. Only `l1_http`/L2–L7 through a real protocol
  outbound does.
- The mock endpoints are loopback — their numbers calibrate the
  harness, not the Internet.
- A failed `l1_http` on a subscription node says nothing about core
  quality without a reachable real endpoint.
- warmup cells are excluded from `l5_summary` statistics.

## Measurement classes and merge boundaries

- `measurement_class` separates incomparable evidence:
  `socks_core` (Windows functional cells — all existing levels),
  `socks_core_throughput` (imported sbench rows),
  `native_utun`, `native_utun_engine`, `native_packet_tunnel`, and
  `function_replay`. Summaries keep per-class status splits
  (`per_measurement_class`); nothing is ranked or aggregated across
  classes. `native_packet_tunnel` (real NE provider) and
  `function_replay` (pttool leaf-function calls into the iOS appex) are
  different classes and can never stand in for each other — see
  `MACOS_NEXT_HANDOVER.md`.
- `import-throughput` accepts only `socks_core_throughput` rows and
  keeps them narrow: pass rows require verifiable engine identity
  (`engine.sha256`), `window.direct_baseline_bytes_per_s`, non-empty
  results, and `exit_code == 0`; `unsupported`/`unavailable` rows pass
  through with their stated reason; rejected lines land in
  `import-rejected.jsonl` and flip the exit code to 2.
- `capability-matrix` proves config validity plus declared peers; it
  runs no protocol traffic. VLESS/VMess/Trojan show `unavailable`
  (`no_peer_configured`) until real peers exist — the run plan is in
  `docs/PROTOCOL-RUN-PLAN.md`.

## Not done / honesty checklist

- [x] per-cell process records + resource fields
- [x] unsupported/fail/timeout/unavailable as first-class statuses
      (`unavailable` = core present but cannot launch — preflight
      `core_unlaunchable`)
- [x] leak scan over all artifacts
- [x] direct + runner controls
- [x] DNS / UDP / soak layers (L2/L6/L7), HTTP battery (L3),
      controlled throughput (L5), speedtest-go arm (L4)
- [x] proxy-confirmation mechanics (hit counts + dead-proxy control)
- [x] ≥7 timed runs per matrix point (configurable `--l5-runs`)
- [ ] QUIC endpoint (cells exist as honest `unsupported`)
- [ ] PacketTunnel same-machine comparison data
- [ ] real-subscription / real-Internet endpoint runs
