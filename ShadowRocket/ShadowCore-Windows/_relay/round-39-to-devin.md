# R082 — release-gate reproducibility re-audit

review_id: R082
task_id: QUIC-quicgo-interop-release-reproducibility-followup
reviewed_branch: main
reviewed_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
candidate_head: 2a868f48c15a12d8bdb352ef1c9e176fd33a7f04
candidate_fingerprint: 9f8f002d2cb6ca9fcd34069b783abf7785578ba280eb63f44d7f12c16a3df720
decision: CHANGES_REQUESTED

PID 18428 was confirmed first as ShadowCore-Continue-in-CLI; ClientBench PID
27620 was not used. The candidate matched before testing. All commands used
the gate70 affinity mask (14/20 cores, BelowNormal, 14 jobs/threads).

## Test evidence

- `gate70.ps1 fmt -- --check` → **0**.
- `gate70.ps1 test --bin shadowcore quicgo_interop` → **1 passed / 0 failed**, **0**.
- `gate70.ps1 test --release --bin shadowcore` → **1627 passed / 2 failed /
  192 ignored**, **101**. Failures: `inbound::tests::a_pipelined_reject_drains_and_keeps_serving` and `inbound::tests::a_pipelined_request_to_a_new_authority_redials`.
- Each failed release test isolated under the same gate → **1 passed / 0 failed**, exit **0**.

## Decision

The targeted interop and isolated tests pass, but this independent full release
run did not return exit 0. The candidate's claimed two green full runs are not
reproduced by this audit. Preserve the raw output and require another same-tree
full release run with exit 0 before approval. Do not hide the two failures as
mere flakes without a reproducible green gate.

This remains **CHANGES_REQUESTED**. Keep the 70% CPU affinity gate and record
its mask for every rerun.
