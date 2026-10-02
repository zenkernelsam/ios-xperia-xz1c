"""One-shot coordination state machine for worker and reviewer wakeups."""
import argparse
import json
import os
from pathlib import Path
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
STATUS = ROOT / "coordination/DEVIN_STATUS.md"
FEEDBACK = ROOT / "coordination/REVIEW_FEEDBACK.md"
TASK = ROOT / "coordination/DEVIN_TASK.md"


def fields(path):
    text = path.read_text(encoding="utf-8")
    values = {}
    for key, value in re.findall(r"(?m)^([a-z_]+):[ \\t]*(.*)$", text):
        # REVIEW_FEEDBACK.md is append-only with the newest entry first.
        # Keep the first occurrence so old history cannot mask the current review.
        values.setdefault(key, value.strip())
    return values, text


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--role", choices=("worker", "reviewer"), required=True)
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args()
    child_env = dict(os.environ, PYTHONIOENCODING="utf-8")
    probe_result = subprocess.run(
        [sys.executable, str(ROOT / "coordination/probe.py")], cwd=ROOT,
        capture_output=True, env=child_env, check=True)
    probe = json.loads(probe_result.stdout.decode("utf-8"))
    status, _ = fields(STATUS)
    feedback, feedback_text = fields(FEEDBACK)
    task, _ = fields(TASK)
    review_id = feedback.get("review_id", "UNKNOWN")
    decision = feedback.get("decision", "UNKNOWN")
    seen = status.get("feedback_seen", "UNKNOWN")
    findings = re.findall(rf"(?m)^### ({re.escape(review_id)}-F\d+)", feedback_text)
    new_feedback = review_id != seen

    if args.role == "worker":
        if new_feedback and ("CHANGES_REQUESTED" in decision or "BLOCKED" in decision):
            action = "FIX_REVIEW"
            command = f"python coordination/handoff.py revising --feedback {review_id}"
            reason = f"new {review_id} {decision}; fix {', '.join(findings) or 'recorded findings'}"
        elif new_feedback and decision.startswith("APPROVED"):
            action = "CONTINUE_TASK"
            command = "python coordination/handoff.py working"
            reason = f"stage approved by {review_id}; start the next task package"
        elif status.get("status") == "READY_FOR_REVIEW" and probe.get("candidate_matches"):
            action = "HOLD_FOR_REVIEW"
            command = "Hold source stable and end this turn; do not poll in a shell."
            reason = f"matching candidate awaits review after {seen}"
        elif status.get("status") == "BLOCKED":
            action = "WORK_UNBLOCKED_SUBTASKS"
            command = "Continue only independent task items; do not poll in a shell."
            reason = "external blocker recorded"
        else:
            action = "CONTINUE_TASK"
            command = "python coordination/handoff.py working"
            reason = f"task {task.get('task_id', 'UNKNOWN')} is not delivered"
    else:
        review_pending = (probe.get("last_review") != review_id
                          or probe.get("source_changed")
                          or probe.get("status_changed"))
        if (status.get("status") == "READY_FOR_REVIEW"
                and probe.get("candidate_matches") and review_pending):
            action = "REVIEW_CANDIDATE"
            command = "Review once, record a new review_id, then end this scheduler run."
            reason = f"stable matching candidate after {seen}"
        else:
            action = "NO_DEEP_REVIEW"
            command = "Run assigned Git sync duties, then end; never sleep/poll in the terminal."
            reason = f"status={status.get('status')} candidate_matches={probe.get('candidate_matches')}"
    result = {
        "role": args.role, "action": action, "reason": reason, "command": command,
        "review_id": review_id, "decision": decision, "feedback_seen": seen,
        "task_id": task.get("task_id"), "status": status.get("status"),
        "candidate_matches": probe.get("candidate_matches"),
        "last_review": probe.get("last_review"),
        "source_changed": probe.get("source_changed"),
        "status_changed": probe.get("status_changed"),
        "source_fingerprint": probe.get("source_fingerprint"),
    }
    if args.json:
        print(json.dumps(result, ensure_ascii=False, indent=2))
    else:
        print(f"ACTION={action}\nREASON={reason}\nNEXT={command}")


if __name__ == "__main__":
    main()
