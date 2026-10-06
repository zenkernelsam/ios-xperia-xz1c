# ClientBench — design notes

## Pipeline

```
sources (cli/env/secrets-file/file)
  → fetch (urllib, timeout, 16 MiB cap, userinfo stripped pre-request)
  → decode (utf-8 → sniff json|yaml|base64-blob|uri-list)
  → parse (per-scheme URI parsers, Clash proxies[], sing-box outbounds[])
  → normalize (Node model, Secret-wrapped auth, TLSConf, Transport)
  → dedup (canonical hash; merges provenance, never by display name)
  → classify (matrix: protocol × cipher × transport × reality → ok | reason)
  → schedule (seeded shuffle: controls + nodes × cores + negatives)
  → run (per-cell: isolated workdir, fresh port, fresh SOCKS creds,
         Job Object, suspended spawn, resume, sampler, probes, kill-tree)
```

## Node identity & dedup

`canonical_hash` covers protocol/address/port/method/auth-digests/
transport/tls/extras — **never** the display name or subscription
index. Secrets enter the hash via a domain-separated SHA-256 digest so
identical credentials dedup while the canonical form only shows `***`.
`node_id = <proto>-<hash[:14]>`.

## Secret lifecycle

- `Secret` wrapper: `repr/str` → `Secret(***)`, not JSON-serializable,
  plaintext reachable only via `.reveal()`.
- `Redactor`: registry of literal secrets (URLs, node creds, per-cell
  SOCKS user/pass). Everything persisted passes through `redact_obj`
  — manifests, nodes, cells, configs-redacted, copied core logs.
- Config with plaintext secrets exists **only** inside `work/<cell>/`,
  deleted at cell end.
- `scan_for_leaks()` sweeps every artifact file at run end;
  any hit → exit 4 and `leaks.json`.
- Node secrets are (re)registered inside `Runner.run` so synthesized
  nodes can't bypass registration.

## Process supervision (Windows)

`ManagedProcess`: Job Object (`KILL_ON_JOB_CLOSE`) →
`CreateProcess` `SUSPENDED|NEW_PROCESS_GROUP|NO_WINDOW` →
`AssignProcessToJobObject` → resume threads via Toolhelp32 snapshot.
A core can't spawn anything before it's caged, and `TerminateJobObject`
kills the whole tree. A descendant sweep before termination detects
anything created in the pre-assignment gap → `orphan_pids`.
stdout/stderr go to log files (no pipe deadlocks).

`ProcessTreeSampler`: 100–250 ms psutil polls of root + descendants:
rss, private bytes, cpu times, threads, handles, connections.
Phases (`idle`/`test`/`drain`) split idle vs steady RSS.
Anything the OS denies is recorded under `sampler_limitations`.

## Cells

| test | what |
|---|---|
| `l0_listen` | config written, spawn, SOCKS port accepts TCP |
| `l0_auth` | greeting with the issued creds (auth off = `auth_offered_noauth_selected`) |
| `l0_auth_neg` | greeting with wrong creds — PASS when rejected (or declared off) |
| `l0_neg_config` | garbage config → validator or nonzero exit expected |
| `l0_neg_port` | held port → core must not serve it |
| `l1_http` | one fetch per attempt through SOCKS5 |
| `l1_http_direct` | runner control — same fetch, no core |
| `l2_local_resolve` | runner control — OS resolver on localhost |
| `l2_dns_udp_direct` | runner control — raw UDP query to the DNS mock |
| `l2_dns_udp_socks` | DNS A query via SOCKS5 UDP ASSOCIATE through the core |
| `l2_dns_tcp_socks` | DNS-over-TCP (RFC 7766) via SOCKS CONNECT |
| `l2_nxdomain` | `nx.*` name through the proxy path — rcode must be 3 |
| `l2_timeout_retry` | `drop.*` name — N attempts must all time out |
| `l3_connect` … `l3_conn_close` | HTTP battery: CONNECT/HEAD/GET/1 MiB/reuse/keep-alive/half-close/redirect/chunked/abrupt-close |
| `l4_speedtest` | speedtest-go `--proxy socks5://..` + `--custom-url` mock |
| `l4_proxy_verify` | runner control — `--proxy` at a dead port must yield 0 hits |
| `l4_speedtest_direct` | runner control — same binary, no proxy |
| `l5_throughput` | warmup + timed runs × direction × concurrency |
| `l5_summary` | median/p95 over the timed runs of one matrix point |
| `l5_direct` | runner control — 1 MiB fetch, no core |
| `l6_udp_echo` | datagrams at sizes 64/512/1400 through UDP ASSOCIATE |
| `l6_udp_burst` | 16 sequenced datagrams — loss/duplicates/reorder, RTT p50/p95 |
| `l6_quic` | honest `unsupported` — no local QUIC endpoint |
| `l7_soak` | periodic traffic for N s — requests, errors, reconnects, resource peaks |

Comparison classes: `direct` (synthetic direct node through the core —
measures core+SOCKS path without a remote), `runner` (no core —
measures the harness itself), and each real core name.

## Probe honesty specifics

- **DNS reply validity**: every DNS answer is checked for the QR bit —
  a datagram that merely echoes the query back (e.g. an echo-only SS
  UDP peer) has QR=0 and is recorded as `dns_not_a_response`, never as
  a resolution. Resolve cells additionally require rcode=0 and at least
  one answer.
- **UDP capability gaps**: RFC1928 reply 7 (`command_not_supported`) is
  a *declared* gap → cell `unsupported`/`unsupported_by_core`. Xray's
  SOCKS5 inbound answers this for UDP ASSOCIATE; the cells exist and
  are graded `unsupported`, not dropped and not faked as pass.
- **Launch preflight**: before any cell work each adapter runs its
  version argv once. An NTSTATUS loader failure (exit ≥ `0xC0000000`,
  e.g. `0xC0000135` STATUS_DLL_NOT_FOUND) means the binary cannot
  start → `l0_launch` cells `unavailable`/`core_unlaunchable`,
  `manifest.cores[*].launchable=false`, and the negative cells are
  gated the same way. A small positive exit is not blocking — the
  binary demonstrably started. `unavailable` never counts as `fail`.
- **Speedtest proxy confirmation**: `--custom-url` pins all traffic to
  a local mock that counts hits. A run that "succeeds" with zero hits
  is `not_proxy_confirmed`; `l4_proxy_verify` runs speedtest-go once
  with `--proxy` pointed at a dead port — any hit proves the flag is
  ignored and every L4 cell becomes suspect.
- **speedtest-go scope**: v1.8.3 maps `--proxy` to
  `http.Transport.Proxy` only. `-p http`/`--ping-mode=http` traffic is
  proxied; `-p tcp` and ICMP ping bypass it — we run the HTTP modes and
  record `packet_loss` as unavailable (`null` + limitation).
- **SS UDP fixture**: the Go interop peer's `-ss-udp` *echoes* the
  decrypted `addr||payload` instead of forwarding. For real end-to-end
  DNS/UDP through the tunnel, `mock/ss_udp.py` implements an actual
  SIP022 forwarder (EVP_BytesToKey + HKDF-SHA1 subkey + AES-256-GCM,
  zero nonce per fresh salt) used by tests and `selftest`.

## Normalized metrics

On cells with traffic, the runner derives (when inputs exist):

- `cpu_seconds_per_gib` = process-tree CPU seconds / GiB moved
- `peak_rss_per_connection` = peak RSS / cell concurrency
- `steady_rss_delta_from_idle` = steady − idle RSS
- `throughput_per_cpu_second`, `bytes_per_handle`, `bytes_per_thread`
- `startup_ms_to_socks_ready` = spawn + ready latency

Raw samples are emitted as individual `l5_throughput` cells
(warmup flagged); `l5_summary` carries median/p95 — aggregation never
replaces the raw rows.

## Adapter contract

`build(node, port, user, pass, redactor) -> PreparedCore`
returns argv, config text, redacted config, config hash, SOCKS
endpoint params, `auth_required` (xray/sing-box enforce user/pass;
ShadowCore serves loopback without auth — recorded as a declared
limitation, and `l0_auth_neg` asserts the declaration).

Capability matrix (`cores/matrix.py`) encodes per-core protocol,
cipher, and transport sets; misses produce `unsupported` cells with a
reason string like `cipher_not_in_xray:aes-256-cfb`.

## Fairness

- Same normalized `Node` → same `node_hash` in every core's cell.
- Same endpoint/payload/attempts; seeded shuffle order.
- One process per cell; teardown verified per cell
  (`all_descendants_exited`, `listening_ports_cleaned`).
- Endpoint written masked (`http://<ip>:port/path`) into every cell.
