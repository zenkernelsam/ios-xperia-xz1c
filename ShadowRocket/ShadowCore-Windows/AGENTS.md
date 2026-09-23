# ShadowCore-Windows scope and roles

## HARDCODE — the reference is PacketTunnel, not the Mac Rust tree

**The Windows implementation clones the original PacketTunnel (the Mach-O binary). The behavioral reference is the IDA evidence (`../analysis/.ida-mcp` corpus + live IDA/py_eval queries) and protocol specifications — NOT `../ShadowCore`. Do not copy or port Mac-side Rust files. When a behavior question arises, answer it from the binary. The Mac tree is read-only comparison at most, never the spec source. Evidence chain: 逆向/规范证据 → 行为契约 → Rust 实现 → 独立互通与回归测试 → 性能测量.**

**To analyze PacketTunnel, use either: (a) the decompiled corpus at `C:\Users\Cisco He\Desktop\Git\Patch\ShadowRocket\analysis\.ida-mcp\raw` (≈20K C files, read-only — filenames begin with `-`, prefix with `./`), or (b) the `ida-pro-mcp` MCP server's `py_eval` on the loaded PacketTunnel IDB (e.g. `idaapi.get_name_ea_simple`, `ida_funcs`, `ida_hexrays.decompile`).**

**If code in this tree was written by referencing `../ShadowCore` (the Mac agents' Rust code) rather than PacketTunnel, re-work it. Unsee ShadowCore; only see the ShadowCore-Windows folder. Anything whose provenance is the Mac tree — not the binary — gets re-derived from IDA evidence and rewritten.**

**At the start of every worker turn run `python coordination/next_action.py --role worker`. Use `coordination/handoff.py` to mark WORKING, REVISING, BLOCKED, or READY so HEAD/fingerprint fields cannot be forgotten. Record milestone evidence and real exit codes in `DEVIN_STATUS.md`; never claim unverified results.**

The user requires an independent Windows project on the existing `main` branch.

- Writable project root: this `ShadowCore-Windows` directory only.
- `../ShadowCore` is the Mac implementation. Do not edit, build, format, test, generate files, or install dependencies there. Read-only comparison is allowed.
- `../analysis` and the live PacketTunnel IDA database are shared read-only evidence. Do not move or edit them.
- Do not use symlinks, hardlinks, path dependencies, or generated output paths that make the Windows implementation write into the Mac project.
- All Windows tools and caches belong in `.tools/`; Cargo output belongs in `core/target/`; logs belong in `core/artifacts/`.
- Do not create a development branch or worktree. Do not use `reset --hard`, blind stash pop, force push, or overwrite one side of a conflict.

Devin implements the active work package from `coordination/DEVIN_TASK.md` and writes `DEVIN_STATUS.md`. Codex reviews, writes feedback, and manages Git synchronization. Devin must not run Git write operations concurrently with Codex.

The user has explicitly authorized Codex to run a cycle every **5 minutes**: back up Windows changes as patches, pull the Mac side's latest commits, resolve Git errors/conflicts, review Windows deliveries, checkpoint Windows work, and push to `origin/main`.
This authorizes normal Git metadata writes and applying already-authored upstream commits (including Mac files). It does not authorize manual Windows development in the Mac directory.

Stage/checkpoint only explicit `ShadowCore-Windows` file paths. Preserve unrelated work, existing stashes, and PacketTunnel inputs. A WIP backup commit is not an acceptance or release decision. Tests and findings must continue to report failures honestly.

Read `DEVIN_HANDOVER.md`, `coordination/REVIEW_PROTOCOL.md`, and `coordination/MIGRATION_NOTES.md`. Old copied Mac documents are historical evidence; their paths, test counts, and setup commands are not Windows instructions.

## Turn protocol — no terminal polling

The worker and reviewer are event-driven sessions. **Never use `sleep`, `timeout`, shell loops, repeated `probe.py`, or log-file polling as a communication channel.** A scheduled agent run or a user Continue is the wakeup mechanism.

- Worker wakeup: run `python coordination/next_action.py --role worker`, execute exactly the returned action, and use `handoff.py` before delivery. After READY, hold source stable and end the turn.
- Reviewer wakeup: run `python coordination/next_action.py --role reviewer`, perform at most one bounded review/sync cycle, record feedback/checkpoint, and end the run. The scheduler provides the next wakeup.
- A new review makes the worker mark REVISING and continue fixing in the same turn. A stage approval advances `DEVIN_TASK.md`; the next worker wakeup begins that package.
- If an external action is genuinely required, mark BLOCKED with completed independent work and one exact user command. Do not infer success from a file merely existing.
- Project files cannot wake an ended Devin session. If Devin has no scheduler/message API, `/loop` or a user Continue is required; do not simulate liveness with a long-running terminal.

## NON-STOP — do not park after a milestone

**The user has directed non-stop operation: completing a milestone, a fix, or a review round is NEVER a reason to end the turn.** After each `handoff.py ready`/`working` checkpoint, immediately resume the goal — pick the next deferred item, the next evidence-driven fidelity sweep, the next unimplemented PacketTunnel surface, or the next portability/migrability improvement — and keep going until the user explicitly stops the session. Keep commits small and atomic so each checkpoint stays reviewable; do not rewrite files that are under active review (per REVIEW_PROTOCOL). "Hold source stable after READY" means no churn on *delivered* code — it does not mean stop working: new work lands in new commits. Only a genuinely external blocker (credentials, hardware, UAC gate awaiting approval) may park a package, and even then continue other packages in the same turn.
