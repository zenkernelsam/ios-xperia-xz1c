"""Scoped backup/pull/checkpoint/push for the user-authorized Windows review loop.

Patch generation uses a separate index. Only explicit Windows paths are staged
for a WIP checkpoint. Conflicts are captured and aborted, never auto-overwritten;
the reviewer then resolves them with both original commits and patches retained.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import time
from datetime import datetime, timezone

PROJECT = Path(__file__).resolve().parents[1]
if PROJECT.name != "ShadowCore-Windows":
    raise RuntimeError("Git synchronization must run from ShadowCore-Windows")
CACHE = PROJECT / ".tools/reviewer"
PATCHES = PROJECT / "coordination/patches"
NO_WINDOW = subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0


class SyncError(RuntimeError):
    pass


def git(*args, env=None, check=True, timeout=120):
    environment = dict(os.environ, GIT_TERMINAL_PROMPT="0", GCM_INTERACTIVE="Never")
    if env:
        environment.update(env)
    result = subprocess.run(["git", *args], cwd=PROJECT, env=environment,
                            capture_output=True, timeout=timeout, creationflags=NO_WINDOW)
    if check and result.returncode:
        raise SyncError(f"git {args[0]} failed ({result.returncode}): " + result.stderr.decode("utf-8", "replace"))
    return result


def text_git(*args):
    return git(*args).stdout.decode("utf-8").strip()


def layout():
    repo = Path(text_git("rev-parse", "--show-toplevel")).resolve()
    prefix = PROJECT.relative_to(repo).as_posix()
    return repo, prefix


def require_main():
    if text_git("branch", "--show-current") != "main":
        raise SyncError("Expected main; no branch was changed")
    if git("rev-parse", "--verify", "MERGE_HEAD", check=False).returncode == 0:
        raise SyncError("An existing merge needs resolution; it was left untouched")
    if git("ls-files", "-u").stdout:
        raise SyncError("Existing unmerged entries were left untouched")
    for name in ("rebase-merge", "rebase-apply", "CHERRY_PICK_HEAD", "REVERT_HEAD"):
        candidate = Path(text_git("rev-parse", "--git-path", name))
        if not candidate.is_absolute():
            candidate = PROJECT / candidate
        if candidate.exists():
            raise SyncError(f"Existing {name} operation was left untouched")


def paths(include_patches=False):
    repo, prefix = layout()
    output = git("-C", str(repo), "ls-files", "-z", "--cached", "--others", "--exclude-standard", "--", prefix).stdout
    candidates = sorted(set(p.decode("utf-8") for p in output.split(b"\0") if p))
    result = []
    for name in candidates:
        if not name.startswith(prefix + "/"):
            raise SyncError("A path escaped the Windows project")
        if not include_patches and name.startswith(prefix + "/coordination/patches/"):
            continue
        path = repo / name
        if path.is_symlink() or not path.resolve().is_relative_to(PROJECT):
            raise SyncError(f"Linked/outside file is not a Windows checkpoint: {name}")
        result.append(name)
    return repo, prefix, result


def tree_digest():
    repo, _, names = paths()
    digest = hashlib.sha256()
    manifest = {}
    for name in names:
        path = repo / name
        value = hashlib.sha256(path.read_bytes()).hexdigest() if path.is_file() else "DELETED"
        manifest[name] = value
        digest.update(name.encode("utf-8") + b"\0" + value.encode("ascii") + b"\0")
    return digest.hexdigest(), manifest


def add_explicit(names, *, repo, env=None):
    for offset in range(0, len(names), 48):
        git("-C", str(repo), "add", "--", *names[offset:offset + 48], env=env)


def backup():
    require_main()
    before, manifest = tree_digest()
    head = text_git("rev-parse", "HEAD")
    repo, prefix, names = paths()
    CACHE.mkdir(parents=True, exist_ok=True)
    alternate = CACHE / "patch-snapshot.index"
    environment = {"GIT_INDEX_FILE": str(alternate)}
    # An empty alternate index avoids loading or staging the Mac/corpus tree.
    git("read-tree", "--empty", env=environment)
    add_explicit([name for name in names if (repo / name).is_file()], repo=repo, env=environment)
    exclusion = ":(exclude)" + prefix + "/coordination/patches/**"
    patch = git("-C", str(repo), "diff", "--cached", "--binary", "--full-index", "--no-ext-diff", head,
                "--", prefix, exclusion, env=environment).stdout
    after, _ = tree_digest()
    if after != before or text_git("rev-parse", "HEAD") != head:
        raise SyncError("Windows source/HEAD changed during backup; retry after the writer settles")
    if not patch:
        return {"status": "NO_WINDOWS_DELTA", "head": head, "digest": before}
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S.%fZ")
    archive = PROJECT / ".tools/backups" / (stamp + "-" + before[:12])
    archive.mkdir(parents=True)
    (archive / "windows.patch").write_bytes(patch)
    index_patch = git("-C", str(repo), "diff", "--cached", "--binary", head, "--", prefix).stdout
    (archive / "staged.patch").write_bytes(index_patch)
    metadata = {"created_at": stamp, "base_commit": head, "windows_digest": before,
                "patch_sha256": hashlib.sha256(patch).hexdigest(), "file_hashes": manifest,
                "meaning": "WIP backup, not acceptance; apply from repository root at base_commit"}
    encoded = json.dumps(metadata, ensure_ascii=False, indent=2) + "\n"
    (archive / "manifest.json").write_text(encoded, encoding="utf-8")
    PATCHES.mkdir(parents=True, exist_ok=True)
    (PATCHES / "latest.patch").write_bytes(patch)
    (PATCHES / "latest.json").write_text(encoded, encoding="utf-8")
    return {"status": "BACKED_UP", "head": head, "digest": before,
            "archive": str(archive.relative_to(PROJECT)), "patch_bytes": len(patch)}


def require_clear_index():
    if git("diff", "--cached", "--quiet", check=False).returncode:
        raise SyncError("Index has staged work; preserve it and coordinate before pull/checkpoint")


def pull():
    require_main()
    before = text_git("rev-parse", "HEAD")
    git("fetch", "origin")
    remote = text_git("rev-parse", "origin/main")
    if git("merge-base", "--is-ancestor", remote, before, check=False).returncode == 0:
        return {"status": "LOCAL_CONTAINS_REMOTE", "head": before, "remote": remote}
    require_clear_index()
    result = git("merge", "--no-edit", "--no-autostash", "origin/main", check=False)
    if result.returncode:
        CACHE.mkdir(parents=True, exist_ok=True)
        (CACHE / "pull-error.log").write_bytes(result.stdout + result.stderr)
        unmerged = git("ls-files", "-u").stdout
        (CACHE / "unmerged.txt").write_bytes(unmerged)
        if git("rev-parse", "--verify", "MERGE_HEAD", check=False).returncode == 0:
            (CACHE / "merge-conflict.patch").write_bytes(git("diff", "--cc", "--binary").stdout)
            git("merge", "--abort")
        raise SyncError("Pull needs conflict/error resolution; originals and patch backups retained. See .tools/reviewer/pull-error.log")
    return {"status": "PULLED", "before": before, "head": text_git("rev-parse", "HEAD"), "remote": remote}


def checkpoint():
    require_main()
    require_clear_index()
    repo, prefix, names = paths(include_patches=True)
    if not names:
        return {"status": "NO_WINDOWS_FILES"}
    # Every argument is an explicit Windows path; no global add, and no inputs,
    # generated tools, or unrelated monorepo files enter the checkpoint.
    add_explicit(names, repo=repo)
    changed = git("-C", str(repo), "diff", "--cached", "--name-only", "-z", "--", prefix).stdout
    selected = [p.decode("utf-8") for p in changed.split(b"\0") if p]
    if not selected:
        return {"status": "NO_CHECKPOINT_NEEDED"}
    digest, _ = tree_digest()
    git("-C", str(repo), "commit", "--only", "-m", f"wip(ShadowCore-Windows): checkpoint {digest[:12]}", "--", *selected)
    return {"status": "CHECKPOINTED", "head": text_git("rev-parse", "HEAD"), "files": len(selected)}


def push():
    require_main()
    for attempt in range(3):
        result = git("push", "origin", "main", check=False)
        if result.returncode == 0:
            return {"status": "PUSHED", "head": text_git("rev-parse", "HEAD")}
        message = result.stdout + result.stderr
        CACHE.mkdir(parents=True, exist_ok=True)
        (CACHE / "push-error.log").write_bytes(message)
        if attempt < 2 and any(marker in message.lower() for marker in (b"non-fast-forward", b"fetch first")):
            pull()
            continue
        raise SyncError("Push failed; no force push attempted. See .tools/reviewer/push-error.log")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("phase", choices=("backup", "pull", "publish", "cycle"))
    args = parser.parse_args()
    CACHE.mkdir(parents=True, exist_ok=True)
    lock = CACHE / "git-sync.lock"
    try:
        handle = os.open(lock, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    except FileExistsError:
        raise SyncError("Another synchronization holds git-sync.lock; inspect its PID before any cleanup")
    try:
        with os.fdopen(handle, "w") as output:
            output.write(json.dumps({"pid": os.getpid(), "started_at": time.time()}))
        actions = {"backup": backup()}
        if args.phase in ("pull", "cycle"):
            actions["pull"] = pull()
        if args.phase in ("publish", "cycle"):
            # publish can follow an independent review. Capture its feedback too.
            if args.phase == "cycle":
                actions["backup_after_pull"] = backup()
            actions["checkpoint"] = checkpoint()
            actions["push"] = push()
        actions["checked_at"] = datetime.now(timezone.utc).isoformat()
        (CACHE / "last-sync.json").write_text(json.dumps(actions, indent=2) + "\n", encoding="utf-8")
        print(json.dumps(actions, ensure_ascii=False, indent=2))
    finally:
        lock.unlink()


if __name__ == "__main__":
    try:
        main()
    except (SyncError, subprocess.TimeoutExpired) as error:
        print(json.dumps({"status": "NEEDS_REVIEWER_RESOLUTION", "error": str(error)}, ensure_ascii=False))
        sys.exit(1)
