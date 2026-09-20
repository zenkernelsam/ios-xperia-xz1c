"""Cheap, local-only review trigger. Never runs builds or changes source files."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
from datetime import datetime, timezone

ROOT = Path(__file__).resolve().parents[1]
if ROOT.name != "ShadowCore-Windows":
    raise RuntimeError("Review probe must live in ShadowCore-Windows")
CORE = ROOT / "core"
STATUS = ROOT / "coordination/DEVIN_STATUS.md"
STATE = ROOT / ".tools/reviewer/state.json"
EXCLUDED = {"target", "artifacts", ".tools", ".git", "__pycache__", "node_modules", ".venv"}


def git(*args):
    result = subprocess.run(["git", *args], cwd=ROOT, capture_output=True,
                            text=True, encoding="utf-8", timeout=10,
                            creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
    if result.returncode:
        raise RuntimeError(result.stderr.strip())
    return result.stdout.strip()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--record", help="Record a completed review ID after writing feedback")
    parser.add_argument("--expect-fingerprint", help="Refuse to record a different code state")
    args = parser.parse_args()
    paths = []
    for directory, dirs, names in os.walk(CORE):
        dirs[:] = sorted(d for d in dirs if d not in EXCLUDED)
        for name in names:
            path = Path(directory) / name
            if not path.is_symlink() and path.suffix not in {".pyc", ".log", ".exe", ".dll", ".zip"}:
                paths.append(path)
    paths.extend([ROOT / ".gitignore", ROOT / "scripts/bench.sh"])
    digest = hashlib.sha256()
    count = 0
    for path in sorted(set(paths), key=lambda p: p.relative_to(ROOT).as_posix()):
        if not path.is_file():
            continue
        digest.update(path.relative_to(ROOT).as_posix().encode("utf-8") + b"\0")
        digest.update(hashlib.sha256(path.read_bytes()).digest())
        count += 1
    fingerprint = digest.hexdigest()
    status_bytes = STATUS.read_bytes() if STATUS.is_file() else b""
    status_hash = hashlib.sha256(status_bytes).hexdigest()
    status_fields = {key: value.strip() for key, value in
                     re.findall(r"^([a-z_]+):[ \t]*(.*)$", status_bytes.decode("utf-8"), re.M)}
    previous = json.loads(STATE.read_text(encoding="utf-8")) if STATE.is_file() else {}
    result = {
        "git_branch": git("branch", "--show-current"),
        "git_head": git("rev-parse", "HEAD"),
        "source_files": count,
        "source_fingerprint": fingerprint,
        "source_changed": previous.get("source_fingerprint") != fingerprint,
        "status_changed": previous.get("status_hash") != status_hash,
        "devin": status_fields,
        "last_review": previous.get("review_id"),
    }
    candidate = status_fields.get("candidate_head", "")
    ancestor = False
    if re.fullmatch(r"[0-9a-fA-F]{40}(?:[0-9a-fA-F]{24})?", candidate):
        check = subprocess.run(["git", "merge-base", "--is-ancestor", candidate, result["git_head"]],
                               cwd=ROOT, capture_output=True, timeout=10,
                               creationflags=subprocess.CREATE_NO_WINDOW if os.name == "nt" else 0)
        ancestor = check.returncode == 0
    # A Mac-only pull may advance this monorepo's HEAD without changing one
    # byte of the Windows candidate. Its content hash is the approval identity.
    result["candidate_matches"] = (result["git_branch"] == "main" and ancestor
                                   and status_fields.get("candidate_fingerprint") == fingerprint)
    if args.record:
        if not re.fullmatch(r"[A-Za-z0-9_-]+", args.record):
            parser.error("review ID must contain only letters, digits, hyphen and underscore")
        if args.expect_fingerprint and args.expect_fingerprint != fingerprint:
            parser.error("source changed; review checkpoint was not recorded")
        STATE.parent.mkdir(parents=True, exist_ok=True)
        state = {"review_id": args.record, "source_fingerprint": fingerprint,
                 "status_hash": status_hash, "git_head": result["git_head"],
                 "recorded_at": datetime.now(timezone.utc).isoformat()}
        temporary = STATE.with_suffix(".tmp")
        temporary.write_text(json.dumps(state, indent=2) + "\n", encoding="utf-8")
        temporary.replace(STATE)
        result["recorded_review"] = args.record
    print(json.dumps(result, ensure_ascii=False, indent=2))


if __name__ == "__main__":
    main()
