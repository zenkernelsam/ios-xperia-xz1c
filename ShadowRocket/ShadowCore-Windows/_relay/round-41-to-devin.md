# R084 — retire verified legacy Go prototype from ShadowCore-Windows

review_id: R084
task_id: retire-legacy-go-prototype
reviewed_branch: main
scope: ShadowCore-Windows only; ShadowCore-Legacy and analysis were read-only
decision: ACTION_REQUIRED

## Naming and lineage

There is no ShadowCore-Next directory or tracked project name in the workspace. The active successor is ShadowCore-Windows; its Rust production crate is core/. ShadowCore-Legacy is the read-only ancestor/evidence tree.

DEVIN_HANDOVER.md already states that README.md still reflects the old Go prototype and that the Rust implementation in core/ is the main implementation. The initial Windows checkpoint commit 5daf350e imported both the Rust tree and a complete top-level Go prototype.

## Evidence

Tracked top-level Go/module inventory:

- ShadowCore-Windows: 139 *.go/go.mod/go.sum files.
- ShadowCore-Legacy: 33 *.go/go.mod/go.sum files.
- The Windows-only Go files are under core/scripts/interop/third_party/amneziawg, core/tests/quicgo, and related test/oracle paths; these do not exist in Legacy and are not the deprecated production prototype.

The deprecated top-level prototype is:

- go.mod
- cmd/shadowcore/main.go
- internal/backend/backend.go
- internal/backend/direct.go
- internal/backend/ss.go
- internal/backend/ss_test.go
- internal/backend/trojan.go
- internal/config/config.go
- internal/inbound/http.go
- internal/inbound/inbound.go
- internal/inbound/socks5.go
- internal/socks/addr.go

Comparison against the same relative files in ShadowCore-Legacy:

- 11 of 12 source/module files are byte-for-byte identical by SHA-256.
- internal/backend/ss.go differs only in whitespace alignment of the wOnce/wErr/wSub/wAEAD/wNonce declarations; no semantic difference.
- go.mod is byte-for-byte identical (module shadowcore, go 1.27).
- No Rust source imports or builds this top-level module.
- The only live reference to this prototype in an executable helper is the top-level scripts/smoke.sh, which runs go build ./cmd/shadowcore and go test ./.... The production benchmark is scripts/bench.sh and builds core/target/release/shadowcore with Cargo.

## Required bounded change

Remove only the verified deprecated top-level Go production prototype and its stale Go-only smoke helper:

- delete go.mod
- delete top-level cmd/shadowcore/
- delete top-level internal/
- delete or replace top-level scripts/smoke.sh so no helper still claims to test the removed Go production binary
- update only the directly affected README/PLAN/SUPER_HANDOVER references so the tree no longer advertises the removed Go prototype; keep historical lineage statements in the audit record

Do not delete or rewrite these live independent test/oracle components:

- core/scripts/interop/**
- core/scripts/kat/**
- core/tests/quicgo/**
- core/scripts/interop/third_party/amneziawg/**
- core/scripts/interop.sh, core/Makefile, core/scripts/smoke.sh, scripts/bench.sh, or the Rust core/** production tree

## Acceptance and safety gates

- Before editing, record the candidate HEAD and confirm only ShadowCore-Windows is writable.
- Do not touch ShadowCore-Legacy, analysis, PacketTunnel, Benchmark, or ClientBench.
- Use the project’s 70% CPU gate/14-of-20 affinity for every compile/test command; do not run parallel full suites because this host has repeated BSODs.
- Run a scoped search proving no top-level production/reference path still points to cmd/shadowcore, top-level internal, or the removed root go.mod.
- Run the smallest relevant Rust checks, then the required Windows release/test gate as available, recording real exit codes and logs.
- Run python coordination/handoff.py ready only after the deletion is complete and tested; refresh candidate head/fingerprint/feedback metadata and set READY_FOR_REVIEW.
- Do not claim that all Go code was removed: the retained Go files are test/oracle components by design.
- If any dependency or test still requires the top-level Go prototype, stop and report the exact path instead of deleting it.
- Keep the final Devin handover line exactly (handover to codex now).

This is a source cleanup task, not permission to alter the Rust implementation or change protocol behavior.
