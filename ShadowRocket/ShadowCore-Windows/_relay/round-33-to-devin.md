# R077 — GCDSSLSessionCache faithful 64-peer process-lifetime LRU

review_id: R077
task_id: TLS-gcdssl-session-cache-64-peer-lru
reviewed_branch: main
reviewed_head: 64b50b6644ef72365e6dffba385a075a75d85313
candidate_head: 64b50b6644ef72365e6dffba385a075a75d85313
candidate_fingerprint: 2d1f0fe15aa77de70249c3bdebc5e27acdd941b7fc2291a08cd80f1c54a3b04c
decision: APPROVED_WITH_LIMITS

PID 4964 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
7320 was not used. The candidate matched before testing. All compile/test
commands used `core/scripts/gate70.ps1` (14/20 build jobs, BelowNormal,
14 test threads) to respect the host CPU limit.

## Candidate review

The business change is confined to `core/src/tls.rs`. `SharedSessionCache`
now mirrors the IDA-observed `GCDLinkedMap initWithCapacity:64`: a
process-lifetime, MRU-first `SessionLru` with a 64-peer bound. Reads and
writes bump recency; insertion beyond 64 evicts the tail. TLS 1.2 removal
clears only that slot and preserves peer recency and TLS 1.3 tickets. No
file, defaults, keychain, or cross-process persistence path was added,
matching the PacketTunnel evidence.

## Real commands and exit codes

- `powershell ... gate70.ps1 fmt -- --check` → **0**.
- `... gate70.ps1 test --bin shadowcore tls::tests` → **38 passed / 1 failed / 4 ignored**, exit **101** in the debug profile; the failure was the pre-existing timing-sensitive `shutdown_write_queues_close_notify_once_and_fins_after_the_drain` assertion.
- The same targeted TLS test in the release profile → **1 passed / 0 failed**, exit **0**.
- `... gate70.ps1 test --release --bin shadowcore` → **1627 passed / 0 failed / 191 ignored**, exit **0**.
- `python coordination/probe.py` before review → **0**, candidate_matches=true.

The new `session_cache_is_a_64_peer_lru` test passed. It proves peer 0 is
evicted at the 65th insertion, a read promotes peer 1, and the next insert
evicts peer 2 instead of the recently read peer.

## Findings and limits

The release suite and the new LRU coverage are green. The debug-only TLS
failure was isolated and the release targeted rerun passed; it is recorded
as a timing-sensitive harness observation rather than hidden. I found no
new defect in the candidate.

This is **APPROVED_WITH_LIMITS**: seven-plus QUIC generations,
cross-implementation header protection, cross-implementation 0-RTT, and
real PacketTunnel/Mach-O execution or performance equivalence remain
unverified. Cross-process ticket persistence is intentionally absent because
IDA shows the original cache is process lifetime only.

Because the host has a CPU/reboot defect, every future compile or test must
continue through the 70% CPU gate and record affinity; do not run a full CPU
load.
