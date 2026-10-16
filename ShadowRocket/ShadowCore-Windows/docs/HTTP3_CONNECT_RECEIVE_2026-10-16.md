# HTTP3 proxy receive ownership — WIP audit

The direct HTTP3 proxy now applies admission before consuming more DATA and
retains receive credit for the lifetime of each allocation. A stopped reader
can no longer turn the proxy's byte deque into an unbounded download buffer.

## Contract and implementation

The queue policy is the same explicit Windows policy used by XHTTP3:
128 KiB per member, 2 MiB per transport generation, and 256 bytes of chunk
overhead. These are not claimed recovered native application-buffer constants.
The native stream receive window is separately represented by
`transport_config_h3`.

- `h3/receive.rs` is shared with XHTTP3. Credit callbacks hold a weak transport
  wake interface in a OnceLock; no new receive mutex or thread was added.
- DATA is admitted before copying. A complete compact plain buffer moves into
  the application queue; fragmented/sparse input copies only an admitted prefix.
  The charge includes retained capacity, not merely the currently unread bytes.
- Padding/protobuf-gRPC state remains incremental. All payload pieces from one
  admitted extent coalesce into one output buffer/credit, avoiding a separate
  allocation and metadata charge for every tiny decoded fragment.
- Partial reads retain the allocation's entire charge. Consuming the last byte
  frees that allocation before returning credit and waking the actual receive
  transport. Readability/EOF is level-triggered; empty queue storage is released.
- Receive wakeups resume only paused readers. QPACK blocked retries and peer
  RESET remain independent of application credit. Old transport credits cannot
  debit a new generation, and retired old members cannot write into a reconnected
  session.

## Validation ledger

Evidence directory: `core/artifacts/packet-tunnel-audit-2026-10-12`.

- Release baseline `http3-connect-receive-before-v1`: while the client pauses
  reading for 3 seconds, the peer submits all 64 MiB, the engine grows by
  **124,186,624 bytes**, and no receive backpressure is observed. Payload/SHA/FIN
  recovery does succeed; the resource check fails. Preserve that distinction.
- Baseline upload hold already passes at 2,535,424 bytes of growth. It is not
  mislabeled as a send failure or as proof of correct pre-handshake/ACK budgets.
- `h2-receive-http3-receive-red1.json`: the old application queue fails the new
  bounded pause/recovery regression.
- Current source:
  `e2133e581d1ad1e22e6a21b76f6ef342a74996614d49befcd3791f53b481fbf0`.
  **188 selected tests pass**: direct HTTP3 29, XHTTP3 89, shared H3 15, DoQ 17,
  MASQUE 20, Hysteria 18. Three shared credit tests moved from XHTTP3 to H3.
  New direct tests cover recovery, pointer transfer, partial-read credit,
  level readiness/EOF and coalesced padding/gRPC fragments.
- Debug `http3-receive-v1`: build 0 / 25.47 seconds, SHA
  `424a2f808345b0206cdc2bbd768c308f7d416a1c0330666d4fe7ac5da6e9b388`.
  Plain 3/13-second stopped-reader runs grow 704,512 / 557,056 bytes. Independent
  padding and gRPC response encoders grow 610,304 / 598,016 bytes. All verify full
  64 MiB, SHA, response EOF and request FIN, with backpressure observed.
- Direct upload recovery (2,539,520 bytes), shared XHTTP3 recovery (557,056 bytes)
  and post-response-FIN upload also pass in debug. All owned jobs terminate and
  identities remain stable.

Release `http3-receive-v1` is complete: build/import exit 0, 208.45 seconds,
12,179,456 bytes, SHA
`9f4d0193cd7d7719b2e3cc9e767a5a36389e0ce160119b3d0d448acc7660f811`,
no libunwind DLL. Independent release stopped-reader growth is 704,512 bytes
plain, 577,536 padding, 589,824 gRPC, and 696,320 for the 13-second plain hold.
All recover full 64 MiB/SHA/FIN. The upload regression passes at 2,514,944 bytes;
that path is still separately pending admission/ACK review.

Five direct metadata/half-close cases, XHTTP receive/send/half-close regressions
and six Xray c8 cells pass. Shared XHTTP receive/send growth is 581,632 / 262,144
bytes. `http3-receive-release-v1-assessment.json` preserves identities and all
results; owned jobs are terminal. These resource checks do not claim overall
throughput or CPU gains. Build/test/probe work remains serialized at
affinity 0x3fff / BelowNormal / Cargo jobs <=14 on the 20-logical-CPU host.

## Remaining scope

Direct-proxy write admission, flush/writer notifications and real ACK retention
still use older logic and need their own checks. Idle-session retirement and the
separate DNS H3 frame path remain open, as do native rate/peer-limit/GOAWAY review,
long-run/loss/reordering/256-flow, earlier unrelated failures and original runtime
comparison. Goal WORKING.
