# ShadowCore-Windows scope and roles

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
