# HTTP3 idle retirement and pool admission — WIP audit

Completed direct HTTP3 transports previously stayed open without a subsequent
pool lookup. Queued member opens were also counted twice, and concurrent pool
selection could oversubscribe the native eight-member limit.

## Evidence and contract

Read-only PacketTunnel corpus: `../analysis/.ida-mcp/raw`.

- `DLWMuxSession total` at `0x1000bbd38` counts active and queued index sets;
  `addStream:` at `0x1000bb87c` inserts each member into exactly one set.
- `isFull` at `0x1000bbb40` checks `reuseTimes > maxReuseTimes || total > 7`.
- `addStream:` suspends the idle timer. `removeStreamId:` at `0x1000bbb8c`
  marks the session idle and resumes its timer when the active set is empty.
- Cached `xhttp-idle-native-contract-v1.json` identifies the ten-second default
  at `0x10055f468` in PacketTunnel SHA `973b3142...c176`.
- `resumeIdleTimer` at `0x1000bc214` schedules `idleTimeout` seconds later;
  `suspendIdleTimer` at `0x1000bc108` suspends it on activity. `shouldRemove`
  at `0x1000bbf94` permits timeout/removal after the reuse limit is exhausted.

The Windows registry already includes queued members. It now counts each once,
and pool selection plus registration occur under the existing pool lock. The
existing QUIC pump waits for the earlier transport or ten-second idle deadline;
there is no extra timer thread or periodic idle polling. Active requests,
accepted output, FIN operations and ACK-retained storage suppress idle expiry.
Checking expiry and accepting a new member share the session state mutex.
The old separate idle-time mutex is removed.

Retired sessions remove their strong pool entry without needing another request.
An empty pool releases its backing allocation. GOAWAY blocks new requests while
existing requests drain; its complete stream-ID semantics remain separate work.

## Validation ledger

Evidence: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- Release baseline `http3-idle-before-v1/result.json`: a verified CONNECT
  transfer completes payload/SHA/request FIN/response EOF, but the exact engine
  QUIC port remains present for the entire 13-second observation. Result:
  `missing_idle_expiry` (exit 1); retained as the original failure.
- `h2-receive-http3-meta-idle-red1.json`: the original queued-member regression
  fails, with 38 existing tests passing.
- `h2-receive-http3-meta-idle-v1.json`: all 44 selected direct HTTP3 tests pass.
  Six idle/pool checks cover double counting, 16 concurrent opens distributed
  within the eight-member limit, stable/restarted idle deadlines, rejecting an
  open after retirement, ACK ownership after registry detachment, strong pool
  release, and reuse/GOAWAY preserving active streams.
- Source `aa7bf59c91e235d654cfec23c6ecc6810fd1d352407dd21ed813c90cb3ac861a`.
- Debug `http3-idle-v1`: build exit 0 / 17.78 seconds, SHA
  `a7e6a43545b4cdda7619ffe473f0f368a179dd1b712fd103d9be316c15c2d859`.
  `http3-idle-debug-v1` expires autonomously at 10.141 seconds after verified
  duplex completion. A 13-second active upload hold survives and recovers all
  64 MiB, growing 262,144 bytes (`http3-idle-upload-long-debug-v1`).

The debug 13-second download hold and post-response-EOF upload also pass;
download private growth is 692,224 bytes.

Release `http3-idle-v1`: build/import exit 0 / 224.83 seconds, 12,193,792 bytes,
SHA `67eee9ed5a831c6bdaabda788ca30c0873cef5f0679f32c8ffab5041a734f7b3`,
no libunwind DLL. The exact engine QUIC port closes after 10.125 seconds without
another request. Both 13-second active holds recover the complete 64 MiB with
SHA/request FIN/response EOF: upload growth 258,048 bytes, download growth
692,224 bytes. Post-response-EOF upload passes too. All children are terminal
and source/binary identities remain stable. Consolidated record:
`http3-idle-release-v1-assessment.json`. Builds and probes are serialized,
affinity 0x3fff / BelowNormal / Cargo jobs <=14.

No throughput/CPU or full-suite claim is made. DNS H3, wider concurrency/retirement, long-run/loss/
reordering/256-flow and earlier unrelated failures remain open. Goal WORKING.
