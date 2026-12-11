"""Per-serial consecutive no_debug_cdc circuit-breaker and post-watchdog cooldown."""
import json
import os
import tempfile
import time
from pathlib import Path

from policy import Refuse, SERIAL

DEFAULT_MAX_CONSECUTIVE_NO_DEBUG_CDC = 2
DEFAULT_COOLDOWN_SECONDS = 15.0
HALT_REASON = "CONSECUTIVE_NO_DEBUG_CDC_HALT"
COOLDOWN_REFUSE_REASON = "POST_NO_DEBUG_CDC_COOLDOWN_REQUIRED"
STATE_ENV_VAR = "LILAC_CDC_GUARD_STATE"
COOLDOWN_ENV_VAR = "LILAC_CDC_COOLDOWN_SECONDS"
MAX_STREAK_ENV_VAR = "LILAC_CDC_MAX_STREAK"


def default_state_path(serial=SERIAL):
    override = os.environ.get(STATE_ENV_VAR)
    if override:
        return Path(override)
    base = Path(os.environ.get("TEMP") or tempfile.gettempdir())
    return base / f"lilac-{serial}-cdc-guard.json"


def _write_json_atomic(path, data):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    pending = path.with_name(path.name + ".new")
    with pending.open("w", encoding="utf-8") as f:
        json.dump(data, f, indent=2)
        f.write("\n")
        f.flush()
        os.fsync(f.fileno())
    pending.replace(path)


def is_no_debug_cdc_outcome(row, cycle_dir=None):
    """Return True if a completed cycle row represents a no_debug_cdc failure."""
    if not isinstance(row, dict):
        return False
    if row.get("live") is True:
        return False
    if cycle_dir is not None:
        events_path = Path(cycle_dir) / "serial-events.jsonl"
        if events_path.is_file():
            saw_no_debug_cdc = False
            saw_attached = False
            try:
                for line in events_path.read_text(encoding="utf-8", errors="replace").splitlines():
                    line = line.strip()
                    if not line:
                        continue
                    ev = json.loads(line)
                    if ev.get("event") == "attached":
                        saw_attached = True
                    if ev.get("event") == "timeout" and ev.get("reason") == "no_debug_cdc":
                        saw_no_debug_cdc = True
            except (OSError, ValueError):
                pass
            if saw_no_debug_cdc:
                return True
            if saw_attached:
                return False
            return False
    return (
        row.get("result") == "STOP_NO_LIVE_SESSION"
        and row.get("reason") in ("SERIAL_WORKER_EXITED", "no_debug_cdc")
    )


class CdcCircuitBreaker:
    """Enforces 2-strike no_debug_cdc halt and post-watchdog cooldown before test4."""

    def __init__(
        self,
        serial=SERIAL,
        state_path=None,
        max_streak=None,
        cooldown_seconds=None,
        now_fn=None,
        sleep_fn=None,
    ):
        self.serial = serial
        self.state_path = Path(state_path) if state_path is not None else default_state_path(serial)
        if max_streak is None:
            max_streak = int(os.environ.get(MAX_STREAK_ENV_VAR, DEFAULT_MAX_CONSECUTIVE_NO_DEBUG_CDC))
        if cooldown_seconds is None:
            cooldown_seconds = float(os.environ.get(COOLDOWN_ENV_VAR, DEFAULT_COOLDOWN_SECONDS))
        if max_streak < 1:
            raise ValueError("max_streak must be >= 1")
        if cooldown_seconds < 0:
            raise ValueError("cooldown_seconds must be >= 0")
        self.max_streak = int(max_streak)
        self.cooldown_seconds = float(cooldown_seconds)
        self.now_fn = now_fn or time.time
        self.sleep_fn = sleep_fn or time.sleep

    def _empty_state(self):
        return {
            "serial": self.serial,
            "consecutive_no_debug_cdc": 0,
            "last_no_debug_cdc_ts": None,
            "last_token": None,
            "last_reason": None,
            "last_result": None,
            "updated_ts": None,
        }

    def load(self):
        state = self._empty_state()
        if not self.state_path.is_file():
            return state
        try:
            raw = json.loads(self.state_path.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            return state
        if not isinstance(raw, dict):
            return state
        if raw.get("serial") not in (None, self.serial):
            return state
        state["consecutive_no_debug_cdc"] = max(0, int(raw.get("consecutive_no_debug_cdc", 0) or 0))
        ts = raw.get("last_no_debug_cdc_ts")
        state["last_no_debug_cdc_ts"] = float(ts) if ts is not None else None
        state["last_token"] = raw.get("last_token")
        state["last_reason"] = raw.get("last_reason")
        state["last_result"] = raw.get("last_result")
        upd = raw.get("updated_ts")
        state["updated_ts"] = float(upd) if upd is not None else None
        return state

    def save(self, state):
        _write_json_atomic(self.state_path, state)
        return state

    def reset(self, *, reason="manual_reset", token=None, emit=None):
        prev = self.load()
        state = self._empty_state()
        state["last_token"] = token
        state["last_reason"] = reason
        state["last_result"] = "RESET"
        state["updated_ts"] = float(self.now_fn())
        self.save(state)
        if emit is not None:
            emit(
                "CDC_CIRCUIT_BREAKER_RESET",
                serial=self.serial,
                previous_streak=prev["consecutive_no_debug_cdc"],
                reason=reason,
                token=token,
            )
        return state

    def check_before_live(self, *, no_cooldown_wait=False, check_stop=None, emit=None):
        state = self.load()
        streak = state["consecutive_no_debug_cdc"]
        if streak >= self.max_streak:
            if emit is not None:
                emit(
                    "CDC_CIRCUIT_BREAKER_HALT",
                    serial=self.serial,
                    consecutive_no_debug_cdc=streak,
                    threshold=self.max_streak,
                    last_no_debug_cdc_ts=state["last_no_debug_cdc_ts"],
                    reason=HALT_REASON,
                )
            raise Refuse(
                f"{HALT_REASON}: {streak} consecutive no_debug_cdc failures for {self.serial} "
                f"(threshold={self.max_streak}); investigate offline or pass "
                f"--reset-no-debug-cdc-streak after physical recovery"
            )
        last_ts = state["last_no_debug_cdc_ts"]
        if streak >= 1 and last_ts is not None and self.cooldown_seconds > 0:
            elapsed = max(0.0, float(self.now_fn()) - float(last_ts))
            remaining = self.cooldown_seconds - elapsed
            if remaining > 0:
                if no_cooldown_wait:
                    if emit is not None:
                        emit(
                            "CDC_COOLDOWN_REFUSED",
                            serial=self.serial,
                            consecutive_no_debug_cdc=streak,
                            remaining_seconds=round(remaining, 3),
                            cooldown_seconds=self.cooldown_seconds,
                        )
                    raise Refuse(
                        f"{COOLDOWN_REFUSE_REASON}: {remaining:.1f}s remaining of "
                        f"{self.cooldown_seconds:.1f}s post-no_debug_cdc cooldown for "
                        f"{self.serial} (--no-cooldown-wait set)"
                    )
                if emit is not None:
                    emit(
                        "CDC_COOLDOWN_WAIT_START",
                        serial=self.serial,
                        consecutive_no_debug_cdc=streak,
                        wait_seconds=round(remaining, 3),
                        cooldown_seconds=self.cooldown_seconds,
                    )
                slept = 0.0
                while slept < remaining:
                    if check_stop is not None:
                        check_stop()
                    step = min(0.5, remaining - slept) if check_stop is not None else (remaining - slept)
                    self.sleep_fn(step)
                    slept += step
                if emit is not None:
                    emit(
                        "CDC_COOLDOWN_WAIT_DONE",
                        serial=self.serial,
                        waited_seconds=round(slept, 3),
                    )
        return state

    def record_outcome(self, row, cycle_dir=None, emit=None):
        state = self.load()
        token = (row.get("artifact") or {}).get("token") if isinstance(row, dict) else None
        if isinstance(row, dict) and (
            row.get("live") is True
            or row.get("reason") == "GOALS_STABLE"
            or row.get("result") == "PASS"
        ):
            prev_streak = state["consecutive_no_debug_cdc"]
            now = float(self.now_fn())
            state["consecutive_no_debug_cdc"] = 0
            state["last_no_debug_cdc_ts"] = None
            state["last_token"] = token
            state["last_reason"] = row.get("reason")
            state["last_result"] = row.get("result")
            state["updated_ts"] = now
            self.save(state)
            if emit is not None:
                emit(
                    "CDC_CIRCUIT_BREAKER_RESET",
                    serial=self.serial,
                    previous_streak=prev_streak,
                    reason=row.get("reason") or "live_session",
                    token=token,
                )
            return state
        if is_no_debug_cdc_outcome(row, cycle_dir=cycle_dir):
            now = float(self.now_fn())
            state["consecutive_no_debug_cdc"] = state["consecutive_no_debug_cdc"] + 1
            state["last_no_debug_cdc_ts"] = now
            state["last_token"] = token
            state["last_reason"] = row.get("reason")
            state["last_result"] = row.get("result")
            state["updated_ts"] = now
            self.save(state)
            if emit is not None:
                emit(
                    "CDC_CIRCUIT_BREAKER_STRIKE",
                    serial=self.serial,
                    consecutive_no_debug_cdc=state["consecutive_no_debug_cdc"],
                    threshold=self.max_streak,
                    last_no_debug_cdc_ts=now,
                    token=token,
                )
            return state
        return state
