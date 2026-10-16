# HTTP3 proxy accepted-write ownership — WIP audit

Direct HTTP3 now admits bytes before copying and distinguishes lower-transport
acceptance from ACK-owned buffer release. Large and pre-handshake writes are
bounded, flush waits for its submission snapshot, and each nonblocking writer
has an independent notification instead of polling a permanently writable UDP
wake socket.

## Contract and implementation

The native reference is the existing DLWHTTP3Session evidence: writeQueue/
currentWrite/ackQueue, high/low gates 65/63, didWriteData versus
notifyAckWriteWithLength, and per-stream padding/protobuf framing. The Windows
policy is 32 KiB per accepted write, 256 KiB per member and 2 MiB per session,
including framing capacity and metadata. These are explicit Windows byte limits.

- The shared `xhttp/send.rs` budget tracks reservations, submission order,
  delivered parts and retained allocations under the existing session mutex.
  The prior extra session-wide writer mutex/condition variable is removed.
- Input is copied once into a buffer with reserved headroom and padding capacity.
  DATA/protobuf/padding headers are filled before that payload; no payload move
  or full-buffer copy is needed to frame it. The whole allocation is handed to
  Quinn as shared Bytes.
- A receipt retains its charge until every Quinn slice is released by ACK/reset.
  QUIC acceptance completes the write/flush callback but does not release memory.
  FIN has a separate zero-byte submission and is queued after accepted DATA.
- Queued allocations are dropped before their reservations are canceled.
  Framed/partially emitted allocations remain charged while any lower reference
  exists. Dispatch/framing is serialized with cancellation under the same mutex.
- Flush snapshots remain stable across writes by another facade. Writer waits
  and lazy UDP notifications are per facade/condition, so one reader or duplicate
  cannot consume another writer's wakeup. Failures wake both blocking and polling
  writers; graceful half-close behavior is preserved.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- `h2-receive-http3-send-red1.json`: all three original cases fail: a 1 MiB write
  is wholly accepted, pre-handshake input exceeds the byte limit, and flush
  succeeds without transport progress.
- Intermediate integration failures are preserved. An empty FIN was initially
  counted as a DATA receipt; the existing FIN-ordering test caught that, and FIN
  now completes its zero-byte ticket without changing the DATA ACK gate.
- `h2-receive-http3-send-v5.json`: nine send tests pass. They include payload
  pointer preservation for plain/padding/gRPC, fixed flush snapshots, shared
  allocation retention during cancellation, independent writer wakes, blocked
  writer cancellation, and actual QUIC acceptance followed by ACK release.
- Current source:
  `3daf16a5e67e5e48cd0c2eb0c76f7d41e5fc60923513aa52163e698e4549796f`.
  **202 selected tests pass**: direct HTTP3 38, XHTTP3 89, shared H3 15, shared
  send budget 5, DoQ 17, MASQUE 20, Hysteria 18.
- Debug `http3-send-v1`: build 0 / 32.07 seconds, SHA
  `aa68e44b87c335673bec177adfae6368c4be75a05028916f8f1f6a1d1185d931`.
  Independent 64 MiB stopped-reader uploads pass in plain, padding and protobuf/
  gRPC modes, including a 13-second plain hold; each grows 262,144 bytes. All
  verify complete payload/SHA and both FIN directions.
- Poll-mode upload and download recovery also pass, with growth 294,912 /
  544,768 bytes. Pipe-mode receive recovery and post-response-FIN upload pass.
  These are diagnostic resource/correctness checks, not production throughput
  claims. All owned debug jobs terminate and identities remain stable.

Release `http3-send-v1` is complete: build/import exit 0, 217.58 seconds,
12,190,208 bytes, SHA
`161fab444e983a4e0d62d426808e0c2c0957efa3e50cbb8a987470b0a7bca45b`,
no libunwind DLL. Independent plain/padding/gRPC/13-second uploads grow
258,048 / 262,144 / 258,048 / 258,048 bytes. Poll upload grows 294,912 bytes.
All verify full 64 MiB/SHA/FIN. The prior upload hold grew about 2.5 MiB; this
comparison is specifically the stopped-reader resource workload.

Plain/padding/gRPC/poll receive recovery grows 561,152 / 708,608 / 708,608 /
684,032 bytes. Six metadata/half-close cases, shared XHTTP upload/download/
half-close and six Xray c8 cells pass. `http3-send-release-v1-assessment.json`
preserves every identity and result. All owned jobs terminate and source/binary
identity stays stable; no broad throughput/CPU gain is claimed. All builds/tests/
probes are serialized at affinity 0x3fff / BelowNormal / Cargo jobs <=14.

## Remaining scope

Idle-session retirement, broader concurrent-flow behavior, DNS H3's independent
frame path and remaining native rate/peer-limit/GOAWAY review still need work.
Long-run/loss/reordering/256-flow, earlier unrelated intermittent failures/slow
sample and original runtime comparison remain open. Goal WORKING.
