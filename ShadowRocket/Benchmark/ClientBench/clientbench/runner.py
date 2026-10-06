"""Run orchestration — cells, schedule, artifacts, exit code.

Cell kinds emitted per (node × core):
  l0_listen    config+spawn+socks listener reachable
  l0_auth      method negotiation with prepared creds (+ negative auth)
  l1_http      one HTTP(S) fetch attempt per cell through SOCKS5

Negative cells per core (once): l0_neg_config, l0_neg_port.
Control cells: direct node per core (comparison_class=direct+core),
and a runner-direct fetch (comparison_class=runner).
"""

from __future__ import annotations

import json
import random
import shutil
import subprocess
import time
from dataclasses import dataclass, field
from pathlib import Path

from . import errors
from .artifacts import RunArtifacts
from .cores.base import CoreAdapter, PreparedCore
from .models import (CORES, Node, PROTO_DIRECT, Subscription, empty_cell,
                     utc_now_iso)
from .pipeline import _register_node_secrets
from .probes.l0 import socks_auth_check
from .probes.l1 import l1_fetch, l1_fetch_direct
from .probes.l2_dns import (l2_dns_tcp_socks, l2_dns_udp_direct,
                            l2_dns_udp_socks, l2_local_resolve,
                            l2_nxdomain, l2_timeout_retry)
from .probes.l3_http import L3_BATTERY
from .probes.l4_speedtest import (l4_run, l4_runner_direct,
                                  l4_verify_proxy_honored)
from .probes.l5_throughput import l5_series, summarize_series
from .probes.l6_udp import l6_quic_unavailable, l6_udp_burst, l6_udp_echo
from .probes.l7_soak import l7_soak
from .proc.ports import alloc_port, hold_port, port_free, release_port
from .proc.supervisor import ManagedProcess
from .secrets import Redactor, mask_host, rand_userpass
from .session import CoreSession
from .util import file_sha256, machine_info, rand_token, utc_iso

EXIT_OK = 0
EXIT_CELLS_FAILED = 1
EXIT_USAGE = 2
EXIT_LEAK = 4


@dataclass
class RunConfig:
    adapters: dict[str, CoreAdapter]
    tests: list[str] = field(default_factory=lambda: ["l0", "l1"])
    l1_url: str = ""
    l1_attempts: int = 3
    l1_expect: str = ""
    l1_insecure: bool = False
    timeout_socks: float = 8.0
    timeout_l1: float = 15.0
    seed: int = 42
    sampler_ms: float = 150.0
    keep_workdir: bool = False
    max_cells: int | None = None
    run_negative: bool = True
    with_direct: bool = True
    with_runner_control: bool = True
    out_dir: Path = Path("artifacts")
    bin_notes: dict = field(default_factory=dict)
    # ---- L2..L7 ----
    origin_url: str = ""                     # defaults to l1_url's origin
    dns_server: tuple[str, int] | None = None
    l4_bin: Path | None = None
    l4_url: str = ""                         # mock speedtest base url
    l4_hits: object = None                   # callable -> int
    l4_verify: bool = True
    l4_timeout: float = 90.0
    l5_size: int = 1 << 20
    l5_warmup: int = 1
    l5_runs: int = 7
    l5_concurrency: list[int] = field(default_factory=lambda: [1, 4, 8])
    l5_directions: list[str] = field(
        default_factory=lambda: ["down", "up", "duplex"])
    l6_udp_target: tuple[str, int] | None = None
    l7_duration_s: float = 60.0
    l7_concurrency: int = 1
    l7_interval_ms: float = 250.0


def _masked_url(url: str) -> str:
    from urllib.parse import urlparse
    p = urlparse(url)
    host = mask_host(p.hostname or "")
    port = p.port or (443 if p.scheme == "https" else 80)
    return f"{p.scheme}://{host}:{port}{p.path or '/'}"


class Runner:
    def __init__(self, cfg: RunConfig, redactor: Redactor | None = None):
        self.cfg = cfg
        self.redactor = redactor or Redactor()
        self.run_id = time.strftime("%Y%m%d-%H%M%S") + "-" + rand_token(4).lower()
        self.artifacts: RunArtifacts | None = None
        self._core_versions: dict[str, str] = {}
        self._launchable: dict[str, dict] = {}

    def _preflight_cores(self) -> None:
        """Run each adapter's launchability check once, before any cell
        work. Results go into the manifest; a core that cannot start
        (e.g. missing runtime DLL) gets an explicit `unavailable` cell
        per node instead of a misleading l0_listen failure."""
        for name, ad in self.cfg.adapters.items():
            pf = getattr(ad, "preflight", None)
            self._launchable[name] = pf() if callable(pf) \
                else {"ok": True}

    def _launch_blocked(self, core: str) -> dict | None:
        pf = self._launchable.get(core) or {"ok": True}
        return None if pf.get("ok", True) else pf

    @staticmethod
    def _adapter_env(ad) -> dict | None:
        ce = getattr(ad, "child_env", None)
        return ce() if callable(ce) else None

    # --------------------------------------------------------------
    def _versions(self) -> dict[str, dict]:
        out: dict[str, dict] = {}
        for name, ad in self.cfg.adapters.items():
            ver = ad.version()
            sha = file_sha256(ad.bin_path) if ad.bin_path.exists() else "missing"
            out[name] = {"version": ver, "bin_sha256": sha,
                         "path_sha256": __import__("hashlib").sha256(
                             str(ad.bin_path).encode()).hexdigest()[:12]}
            self._core_versions[name] = ver
        return out

    # --------------------------------------------------------------
    def run(self, nodes: list[Node], subs: list[Subscription]) -> int:
        self.artifacts = RunArtifacts(self.cfg.out_dir, self.run_id, self.redactor)
        started = utc_iso()
        # Register every node's secrets at the point of use — callers that
        # bypass load_nodes (synthetic/control nodes) must not leak either.
        for n in nodes:
            _register_node_secrets(n, self.redactor)
        cores_meta = self._versions()
        self._preflight_cores()
        for name, pf in self._launchable.items():
            cores_meta[name]["launchable"] = pf.get("ok", True)
            if not pf.get("ok", True):
                cores_meta[name]["preflight"] = pf
        for name, ad in self.cfg.adapters.items():
            epe = getattr(ad, "env_path_extra", None)
            if epe:
                cores_meta[name]["env_path_extra"] = list(epe)
        manifest = {
            "run_id": self.run_id, "started_at": started, "seed": self.cfg.seed,
            "tests": self.cfg.tests,
            "endpoint": _masked_url(self.cfg.l1_url) if self.cfg.l1_url else None,
            "cores": cores_meta,
            "timeouts": {"socks": self.cfg.timeout_socks,
                         "l1": self.cfg.timeout_l1},
            "machine": machine_info(),
            "nodes_total": len(nodes),
            "subscriptions": [s.subscription_id for s in subs],
            "comparison_classes": self._comparison_classes(),
            "limitations": self._global_limitations(),
        }
        self.artifacts.write_manifest(manifest)
        self.artifacts.write_subscriptions([s.public() for s in subs])
        self.artifacts.write_nodes([n.public() for n in nodes])

        schedule = self._schedule(nodes)
        for item in schedule:
            kind = item[0]
            if kind == "node":
                _, node, core = item
                self._run_node_cell(node, core)
            elif kind == "neg_config":
                _, core = item
                self._run_neg_config(core)
            elif kind == "neg_port":
                _, core = item
                self._run_neg_port(core)
            elif kind == "runner_direct":
                self._run_runner_direct()

        extra = {"ended_at": utc_iso()}
        self.artifacts.finalize(extra)
        leaks = self.artifacts.scan_for_leaks()
        if leaks:
            (self.artifacts.dir / "leaks.json").write_text(
                json.dumps({"leaked_files": leaks}, indent=2))
            print(f"[clientbench] SECRET LEAK in artifacts: {leaks}")
            return EXIT_LEAK
        failed = self.artifacts._failures
        return EXIT_CELLS_FAILED if any(
            b["status"] in ("fail", "timeout") for b in failed.values()) else EXIT_OK

    # --------------------------------------------------------------
    def _comparison_classes(self) -> list[str]:
        out = [c for c in self.cfg.adapters]
        if self.cfg.with_direct:
            out.append("direct")
        if self.cfg.with_runner_control:
            out.append("runner")
        return out

    def _global_limitations(self) -> list[str]:
        lims = ["exit_ip_only_when_endpoint_reports_it",
                "no_geoip_lookup",
                "sampler_overhead_not_subtracted",
                "packettunnel_performance_unverified"]
        missing = [l for l in ("l2", "l3", "l4", "l5", "l6", "l7")
                   if l not in self.cfg.tests]
        if missing:
            lims.append("levels_not_run:" + "+".join(missing))
        if "l2" in self.cfg.tests and not self.cfg.dns_server:
            lims.append("l2_skipped:no_dns_server")
        if "l4" in self.cfg.tests and not self.cfg.l4_bin:
            lims.append("l4_skipped:no_speedtest_bin")
        if "l4" in self.cfg.tests and self.cfg.l4_bin \
                and not self.cfg.l4_url:
            lims.append("l4_skipped:no_custom_url_or_mock")
        if "l6" in self.cfg.tests and not self.cfg.l6_udp_target:
            lims.append("l6_udp_skipped:no_udp_echo_target")
        if not (self.cfg.origin_url or self.cfg.l1_url):
            skipped = [l for l in ("l3", "l5", "l7") if l in self.cfg.tests]
            if skipped:
                lims.append("no_origin_skipped:" + "+".join(skipped))
        for name, ad in self.cfg.adapters.items():
            if name == "shadowcore":
                lims.append("shadowcore_loopback_auth_not_enforced")
        for name, pf in self._launchable.items():
            if not pf.get("ok", True):
                ws = pf.get("winstatus")
                lims.append(f"core_unlaunchable:{name}"
                            + (f":{ws}" if ws else ""))
        return lims

    def _schedule(self, nodes: list[Node]) -> list[tuple]:
        items: list[tuple] = []
        if self.cfg.with_direct:
            ctrl = Node(protocol=PROTO_DIRECT, name="control-direct",
                    address="", port=0, synthetic=True).finalize()
            for core in self.cfg.adapters:
                items.append(("node", ctrl, core))
        for node in nodes:
            for core in self.cfg.adapters:
                items.append(("node", node, core))
        if self.cfg.run_negative:
            for core in self.cfg.adapters:
                items.append(("neg_config", core))
                items.append(("neg_port", core))
        if self.cfg.with_runner_control and self.cfg.tests:
            items.append(("runner_direct",))
        rng = random.Random(self.cfg.seed)
        rng.shuffle(items)
        if self.cfg.max_cells:
            items = items[:self.cfg.max_cells]
        return items

    # --------------------------------------------------------------
    def _new_cell(self, node: Node | None, core: str, test: str,
                  comparison_class: str) -> dict:
        c = empty_cell()
        c["run_id"] = self.run_id
        c["core"] = core
        c["test"] = test
        c["core_version"] = self._core_versions.get(core)
        c["comparison_class"] = comparison_class
        c["endpoint"] = _masked_url(self.cfg.l1_url) if self.cfg.l1_url else None
        if node is not None:
            c["node_id"] = node.node_id
            c["node_protocol"] = node.protocol
            c["node_hash"] = node.canonical_hash
            if node.sources:
                c["subscription_id"] = node.sources[0].subscription_id
        return c

    def _emit_all(self, cells: list[dict], sess: CoreSession | None,
                  prepared: PreparedCore | None, node: Node, core: str,
                  logs: dict | None = None) -> None:
        """Fill shared process/resource fields then emit every cell."""
        res = sess.result if sess else None
        td = res.teardown if res else None
        tree = res.tree if res else None
        log_path = ";".join((logs or {}).values()) or None
        for c in cells:
            if prepared:
                c["config_hash"] = prepared.config_hash
                lims = list(prepared.limitations)
                if c.get("measurement_limitation"):
                    lims.append(c["measurement_limitation"])
                c["measurement_limitation"] = ";".join(lims) or None
            if res:
                c["root_pid"] = res.process_record.get("root_pid")
                c["startup_ms"] = res.spawn_ms
                c["socks_ready_ms"] = res.socks_ready_ms
                c["duration_ms"] = c.get("duration_ms") or res.spawn_ms
            if log_path and not c.get("log_path"):
                c["log_path"] = log_path
            if td:
                c["teardown_ms"] = td.teardown_ms
                c["all_descendants_exited"] = td.all_descendants_exited
                c["orphan_process_count"] = len(td.orphan_pids)
                c["exit_code"] = td.root_exit_code
            if tree:
                c["total_cpu_ms"] = tree.total_cpu_ms
                c["cpu_ms"] = tree.total_cpu_ms
                c["peak_rss_bytes"] = tree.peak_rss
                c["steady_rss_bytes"] = tree.steady_rss
                c["idle_rss_bytes"] = tree.idle_rss
                c["peak_private_bytes"] = tree.peak_private
                c["thread_count"] = tree.peak_threads
                c["handle_count"] = tree.peak_handles
                c["connection_count"] = tree.peak_conns
                if tree.limitations:
                    prev = c.get("measurement_limitation") or ""
                    c["measurement_limitation"] = ";".join(
                        x for x in [prev, "sampler:" + "+".join(tree.limitations)]
                        if x)
                if c.get("bytes") and tree.total_cpu_ms is not None:
                    gib = c["bytes"] / (1024 ** 3)
                    if gib > 0:
                        c["cpu_seconds_per_gib"] = round(
                            (tree.total_cpu_ms / 1000.0) / gib, 3)
            # ---- normalized metrics (null when not computable) --------
            conns = c.get("concurrency") or 1
            if tree:
                if tree.peak_rss is not None and conns:
                    c["peak_rss_per_connection"] = round(
                        tree.peak_rss / conns)
                if tree.steady_rss is not None and tree.idle_rss is not None:
                    c["steady_rss_delta_from_idle"] = (
                        tree.steady_rss - tree.idle_rss)
                if tree.peak_handles:
                    b = c.get("bytes") or 0
                    c["bytes_per_handle"] = round(b / tree.peak_handles) \
                        if b else None
                if tree.peak_threads:
                    b = c.get("bytes") or 0
                    c["bytes_per_thread"] = round(b / tree.peak_threads) \
                        if b else None
                if c.get("throughput_mbps") and tree.total_cpu_ms:
                    cpu_s = tree.total_cpu_ms / 1000.0
                    if cpu_s > 0:
                        c["throughput_per_cpu_second"] = round(
                            c["throughput_mbps"] / cpu_s, 3)
            if res and res.socks_ready_ms is not None:
                c["startup_ms_to_socks_ready"] = round(
                    res.spawn_ms + res.socks_ready_ms, 3)
            if td:
                c["cleanup_ms"] = td.teardown_ms
            self.artifacts.emit(c)

    # --------------------------------------------------------------
    def _run_node_cell(self, node: Node, core: str) -> None:
        assert self.artifacts is not None
        ad = self.cfg.adapters[core]
        cell_id = f"{node.node_id[:18]}-{core}"
        cells: list[dict] = []
        sess: CoreSession | None = None
        prepared: PreparedCore | None = None

        ok, reason = ad.supports(node)
        if not ok:
            c = self._new_cell(node, core, "unsupported", core)
            c.update(status=errors.UNSUPPORTED, error_class=reason,
                     started_at=utc_iso())
            cells.append(c)
            self._emit_all(cells, None, None, node, core)
            return

        blocked = self._launch_blocked(core)
        if blocked is not None:
            c = self._new_cell(node, core, "l0_launch", core)
            c.update(status=errors.UNAVAILABLE,
                     error_class=errors.CORE_UNLAUNCHABLE,
                     detail="preflight: "
                            f"exit={blocked.get('exit_code')} "
                            f"{blocked.get('winstatus') or ''} "
                            f"{blocked.get('detail') or ''}".strip(),
                     started_at=utc_iso())
            cells.append(c)
            self._emit_all(cells, None, None, node, core)
            return

        port = alloc_port()
        user, pw = rand_userpass()
        # register BEFORE build so config_redacted masks the creds
        self.redactor.register(user)
        self.redactor.register(pw)
        try:
            prepared = ad.build(node, port, user, pw, self.redactor)
        except Exception as e:
            release_port(port)
            c = self._new_cell(node, core, "config_gen", core)
            c.update(status=errors.FAIL, error_class=errors.CONFIG_INVALID,
                     detail=f"adapter_build:{type(e).__name__}",
                     started_at=utc_iso())
            cells.append(c)
            self._emit_all(cells, None, None, node, core)
            return
        self.artifacts.write_redacted_config(cell_id, prepared.config_redacted)
        workdir = self.artifacts.cell_dir(cell_id)
        sess = CoreSession(prepared, node, workdir, self.redactor,
                           sampler_interval_ms=self.cfg.sampler_ms)

        c_listen = self._new_cell(node, core, "l0_listen", core)
        c_listen["started_at"] = utc_iso()
        t0 = time.perf_counter()
        try:
            sess.start(env=self._adapter_env(ad))
        except Exception as e:
            release_port(port)
            c_listen.update(status=errors.FAIL,
                            error_class=errors.SPAWN_FAILED,
                            detail=type(e).__name__,
                            duration_ms=(time.perf_counter() - t0) * 1000)
            cells.append(c_listen)
            self._emit_all(cells, sess, prepared, node, core)
            return

        ready = sess.wait_ready(timeout_s=self.cfg.timeout_socks)
        c_listen["duration_ms"] = round(
            sess.result.spawn_ms + (sess.result.socks_ready_ms or 0), 3)
        if not ready:
            c_listen.update(status=errors.FAIL,
                            error_class=sess.result.ready_error_class,
                            detail=sess.result.ready_detail)
            cells.append(c_listen)
            self._finish(sess, prepared, cells, node, core, cell_id)
            return
        c_listen.update(status=errors.PASS,
                        socks_ready_ms=sess.result.socks_ready_ms)
        cells.append(c_listen)

        # ---- l0 auth -------------------------------------------------
        if "l0" in self.cfg.tests:
            sess.set_phase("idle")
            for label, wrong in (("l0_auth", False), ("l0_auth_neg", True)):
                c = self._new_cell(node, core, label, core)
                c["started_at"] = utc_iso()
                r = socks_auth_check(sess, wrong_creds=wrong)
                if label == "l0_auth":
                    c["socks_method"] = r.get("method")
                    c["latency_ms"] = r.get("ms")
                    if r["ok"]:
                        c["status"] = errors.PASS
                        if not prepared.auth_required:
                            c["detail"] = "auth_offered_noauth_selected"
                            c["measurement_limitation"] = (
                                "inbound_auth_not_enforced")
                    else:
                        c.update(status=errors.FAIL,
                                 error_class=r["error_class"],
                                 detail=r["detail"])
                else:  # negative auth probe
                    if r["ok"]:
                        # wrong creds accepted
                        c.update(status=errors.FAIL,
                                 error_class="auth_bypass",
                                 detail="wrong_credentials_accepted" if
                                 prepared.auth_required else
                                 "auth_not_enforced_by_design")
                        if not prepared.auth_required:
                            c["status"] = errors.PASS
                            c["detail"] = "auth_not_enforced_loopback"
                    else:
                        c["status"] = errors.PASS
                        c["detail"] = f"rejected:{r['error_class']}"
                cells.append(c)

        # ---- l1 http -------------------------------------------------
        if "l1" in self.cfg.tests and self.cfg.l1_url:
            sess.set_phase("test")
            for i in range(max(1, self.cfg.l1_attempts)):
                c = self._new_cell(node, core, "l1_http", core)
                c["attempt"] = i + 1
                c["started_at"] = utc_iso()
                r = l1_fetch(prepared.socks_host, prepared.socks_port,
                             prepared.socks_user, prepared.socks_pass,
                             self.cfg.l1_url, timeout=self.cfg.timeout_l1,
                             insecure_endpoint=self.cfg.l1_insecure,
                             expect_substring=(self.cfg.l1_expect.encode()
                                               if self.cfg.l1_expect else None))
                c["duration_ms"] = r.total_ms
                c["connect_ms"] = r.connect_ms
                c["tls_ms"] = r.tls_ms
                c["ttfb_ms"] = r.ttfb_ms
                c["bytes"] = r.bytes_body
                c["http_status"] = r.http_status
                c["socks_method"] = r.socks_method
                c["socks_reply"] = r.socks_reply
                c["latency_ms"] = r.ttfb_ms
                c["detail"] = r.detail or None
                if r.remote_ip:
                    c["detail"] = (r.detail + ";" if r.detail else "") + \
                        f"exit_ip:{r.remote_ip}"
                if r.total_ms and r.bytes_body and r.total_ms > 0:
                    c["throughput_mbps"] = round(
                        r.bytes_body * 8 / (r.total_ms / 1000.0) / 1e6, 3)
                if r.ok:
                    c["status"] = errors.PASS
                    c["proxy_confirmation"] = (
                        "socks5_path_only" if not node.synthetic
                        else "synthetic_node_path")
                else:
                    c["status"] = (errors.STATUS_TIMEOUT if
                                   r.error_class == errors.TIMEOUT
                                   else errors.FAIL)
                    c["error_class"] = r.error_class
                cells.append(c)
        sess.set_phase("test")
        cells += self._run_levels(sess, prepared, node, core)
        sess.set_phase("drain")

        self._finish(sess, prepared, cells, node, core, cell_id)

    # --------------------------------------------------------------
    def _probe_cell(self, node: Node, core: str, test: str,
                    r: dict, **extra) -> dict:
        """Map a probe result dict into a cell."""
        c = self._new_cell(node, core, test, core)
        c["started_at"] = r.get("started_at") or utc_iso()
        status = r.pop("status", None) or r.get("status_override")
        if status is None:
            status = (errors.PASS if r.get("ok") else
                      errors.STATUS_TIMEOUT
                      if r.get("error_class") == errors.TIMEOUT
                      else errors.FAIL)
        c["status"] = status
        c["error_class"] = r.get("error_class")
        c["detail"] = r.get("detail") or None
        for k in ("duration_ms", "ttfb_ms", "latency_ms", "jitter_ms",
                  "connect_ms", "bytes", "http_status", "throughput_mbps",
                  "reconnect_count", "concurrency", "direction",
                  "packet_loss", "proxy_confirmation",
                  "measurement_limitation", "body_sha256"):
            if r.get(k) is not None and k in c:
                c[k] = r[k]
        for k, v in extra.items():
            if k in c:
                c[k] = v
        # probe-specific extras go to detail when no dedicated column
        extras = {k: v for k, v in r.items() if k not in c
                  and k not in ("ok", "status", "status_override")
                  and v is not None}
        if extras:
            c["detail"] = (c["detail"] + ";" if c["detail"] else "") + \
                json.dumps(extras, ensure_ascii=False)[:600]
        return c

    def _run_levels(self, sess: CoreSession, prepared: PreparedCore,
                    node: Node, core: str) -> list[dict]:
        """Dispatch the enabled L2..L7 probes inside one live session."""
        cells: list[dict] = []
        tests = set(self.cfg.tests)
        origin = self.cfg.origin_url
        if not origin and self.cfg.l1_url:
            from urllib.parse import urlparse
            u = urlparse(self.cfg.l1_url)
            if u.hostname:
                origin = f"{u.scheme or 'http'}://{u.hostname}:" \
                    f"{u.port or (443 if u.scheme == 'https' else 80)}"

        if "l2" in tests and self.cfg.dns_server:
            dns = self.cfg.dns_server
            for tname, r in (
                ("l2_dns_udp_socks",
                 l2_dns_udp_socks(prepared, dns, "origin.test")),
                ("l2_dns_tcp_socks",
                 l2_dns_tcp_socks(prepared, dns, "origin.test")),
                ("l2_nxdomain",
                 l2_nxdomain(prepared, dns, "nx.origin.test")),
                ("l2_timeout_retry",
                 l2_timeout_retry(prepared, dns, "drop.origin.test",
                                  retries=2)),
            ):
                c = self._probe_cell(node, core, tname, r)
                c["endpoint"] = (f"dns://{mask_host(dns[0])}:{dns[1]}")
                cells.append(c)

        origin_masked = _masked_url(origin) if origin else None
        if "l3" in tests and origin:
            for name, fn in L3_BATTERY:
                try:
                    r = fn(prepared, origin)
                except Exception as e:
                    r = {"ok": False, "error_class": errors.CONNECT_FAILED,
                         "detail": f"probe_exc:{type(e).__name__}"}
                c = self._probe_cell(node, core, name, r)
                c["endpoint"] = origin_masked
                cells.append(c)

        if "l4" in tests and self.cfg.l4_bin and self.cfg.l4_url:
            hits_fn = self.cfg.l4_hits or (lambda: 0)
            r = l4_run(Path(self.cfg.l4_bin), prepared, self.cfg.l4_url,
                       hits_fn, timeout=self.cfg.l4_timeout)
            c = self._probe_cell(node, core, "l4_speedtest", r)
            c["endpoint"] = _masked_url(self.cfg.l4_url)
            cells.append(c)

        if "l5" in tests and origin:
            for direction in self.cfg.l5_directions:
                for conc in self.cfg.l5_concurrency:
                    series = l5_series(prepared, origin, direction,
                                       self.cfg.l5_size, conc,
                                       self.cfg.l5_warmup, self.cfg.l5_runs)
                    for i, r in enumerate(series):
                        c = self._probe_cell(node, core, "l5_throughput", r,
                                             direction=direction,
                                             concurrency=conc,
                                             attempt=r.get("attempt", i + 1))
                        c["warmup"] = bool(r.get("warmup"))
                        c["endpoint"] = origin_masked
                        cells.append(c)
                    s = summarize_series(series)
                    sc = self._new_cell(node, core, "l5_summary", core)
                    sc.update(status=errors.PASS, started_at=utc_iso(),
                              direction=direction, concurrency=conc,
                              endpoint=origin_masked,
                              detail=json.dumps(s))
                    cells.append(sc)

        if "l6" in tests:
            udp_ok = node.udp if node.udp is not None else True
            if not udp_ok or not self.cfg.l6_udp_target:
                reason = ("no_udp_echo_target" if not self.cfg.l6_udp_target
                          else "node_declares_no_udp")
                c = self._new_cell(node, core, "l6_udp_echo", core)
                c.update(status=errors.UNSUPPORTED,
                         error_class=errors.UNAVAILABLE_ENDPOINT,
                         detail=reason, started_at=utc_iso())
                cells.append(c)
            else:
                tgt = self.cfg.l6_udp_target
                for size in (64, 512, 1400):
                    c = self._probe_cell(
                        node, core, "l6_udp_echo",
                        l6_udp_echo(prepared, tgt, size=size))
                    c["endpoint"] = f"udp://{mask_host(tgt[0])}:{tgt[1]}"
                    cells.append(c)
                c = self._probe_cell(
                    node, core, "l6_udp_burst",
                    l6_udp_burst(prepared, tgt))
                c["endpoint"] = f"udp://{mask_host(tgt[0])}:{tgt[1]}"
                cells.append(c)
            cells.append(self._probe_cell(node, core, "l6_quic",
                                          l6_quic_unavailable()))

        if "l7" in tests and origin:
            c = self._probe_cell(
                node, core, "l7_soak",
                l7_soak(prepared, origin,
                        duration_s=self.cfg.l7_duration_s,
                        concurrency=self.cfg.l7_concurrency,
                        small_interval_ms=self.cfg.l7_interval_ms))
            c["endpoint"] = origin_masked
            cells.append(c)

        return cells

    # --------------------------------------------------------------
    def _finish(self, sess: CoreSession, prepared: PreparedCore,
                cells: list[dict], node: Node, core: str, cell_id: str) -> None:
        assert self.artifacts is not None
        sess.teardown()
        logs = self.artifacts.save_logs(cell_id, sess.workdir)
        self.artifacts.write_process_record(cell_id, sess.result.process_record)
        sess.finalize_workdir(keep=self.cfg.keep_workdir)
        self._emit_all(cells, sess, prepared, node, core, logs=logs)

    # --------------------------------------------------------------
    def _run_neg_config(self, core: str) -> None:
        """Negative cell: garbage config must be rejected by the core."""
        assert self.artifacts is not None
        ad = self.cfg.adapters[core]
        c = self._new_cell(None, core, "l0_neg_config", core)
        c["started_at"] = utc_iso()
        blocked = self._launch_blocked(core)
        if blocked is not None:
            c.update(status=errors.UNAVAILABLE,
                     error_class=errors.CORE_UNLAUNCHABLE,
                     detail=f"preflight: exit={blocked.get('exit_code')} "
                            f"{blocked.get('winstatus') or ''}".strip())
            self.artifacts.emit(c)
            return
        workdir = self.artifacts.cell_dir(f"negcfg-{core}")
        workdir.mkdir(parents=True, exist_ok=True)
        bad = {"listen": "127.0.0.1:0", "servers": [{"type": "Nonexistent"}],
               "inbounds": "definitely-not-a-list", "outbounds": [123]}
        cfg_path = workdir / "config.json"
        cfg_path.write_text(json.dumps(bad), encoding="utf-8")
        t0 = time.perf_counter()
        validate = ad.validate_argv(cfg_path)
        if validate is not None:
            try:
                p = subprocess.run(validate, capture_output=True, timeout=15,
                                   encoding="utf-8", errors="replace",
                                   cwd=str(workdir), env=self._adapter_env(ad))
                c["exit_code"] = p.returncode
                if p.returncode != 0:
                    c["status"] = errors.PASS
                    c["detail"] = "config_rejected_by_validator"
                else:
                    c["status"] = errors.FAIL
                    c["error_class"] = errors.CONFIG_INVALID
                    c["detail"] = "garbage_config_accepted"
            except subprocess.TimeoutExpired:
                c["status"] = errors.STATUS_TIMEOUT
                c["error_class"] = errors.TIMEOUT
        else:
            # no validator: spawn and require a fast nonzero exit
            mp = ManagedProcess(argv=[str(ad.bin_path), "-config", "config.json"]
                                if core == "shadowcore" else
                                [str(ad.bin_path), "run", "-c", "config.json"],
                                workdir=workdir, env=self._adapter_env(ad))
            try:
                mp.start()
                code = mp.wait(timeout=5.0)
                if code is not None and code != 0:
                    c["status"] = errors.PASS
                    c["detail"] = "config_rejected_by_core"
                    c["exit_code"] = code
                elif code is None:
                    c["status"] = errors.FAIL
                    c["error_class"] = errors.CONFIG_INVALID
                    c["detail"] = "core_running_despite_bad_config"
                else:
                    c["status"] = errors.FAIL
                    c["error_class"] = errors.CONFIG_INVALID
                    c["detail"] = "exit_0_on_bad_config"
                    c["exit_code"] = code
            finally:
                mp.kill_tree()
        c["duration_ms"] = (time.perf_counter() - t0) * 1000
        self.artifacts.save_logs(f"negcfg-{core}", workdir)
        shutil.rmtree(workdir, ignore_errors=True)
        self.artifacts.emit(c)

    def _run_neg_port(self, core: str) -> None:
        """Negative cell: a held port must not be served by the core."""
        assert self.artifacts is not None
        ad = self.cfg.adapters[core]
        c = self._new_cell(None, core, "l0_neg_port", core)
        c["started_at"] = utc_iso()
        blocked = self._launch_blocked(core)
        if blocked is not None:
            c.update(status=errors.UNAVAILABLE,
                     error_class=errors.CORE_UNLAUNCHABLE,
                     detail=f"preflight: exit={blocked.get('exit_code')} "
                            f"{blocked.get('winstatus') or ''}".strip())
            self.artifacts.emit(c)
            return
        port = alloc_port()
        holder = hold_port("127.0.0.1", port)
        workdir = self.artifacts.cell_dir(f"negport-{core}")
        workdir.mkdir(parents=True, exist_ok=True)
        node = Node(protocol=PROTO_DIRECT, name="neg-port", address="",
                    port=0, synthetic=True)
        node.finalize()
        t0 = time.perf_counter()
        mp: ManagedProcess | None = None
        try:
            prepared = ad.build(node, port, "u", "p", self.redactor)
            (workdir / prepared.config_filename).write_text(
                prepared.config_text, encoding="utf-8")
            argv = list(prepared.argv)
            mp = ManagedProcess(argv=argv, workdir=workdir,
                                env=self._adapter_env(ad))
            mp.start()
            # wait for the core to either die on the conflict or hang in a
            # retry loop — both are informative; a serve on the held port
            # would mean it stole our socket (impossible, holder keeps it).
            code = mp.wait(timeout=4.0)
            if code is None:
                code = mp.exit_code()
            if code is not None and code != 0:
                c["status"] = errors.PASS
                c["detail"] = "exited_on_conflict"
                c["exit_code"] = code
            elif code is None:
                # core alive without owning the port = retry loop / hang
                c["status"] = errors.FAIL
                c["error_class"] = errors.PORT_CONFLICT
                c["detail"] = "bind_retry_loop_or_hang"
            else:
                c["status"] = errors.FAIL
                c["error_class"] = errors.PORT_CONFLICT
                c["detail"] = "exit_0_on_conflict"
                c["exit_code"] = code
        finally:
            if mp is not None:
                mp.kill_tree()
            holder.close()
            release_port(port)
        c["duration_ms"] = (time.perf_counter() - t0) * 1000
        self.artifacts.save_logs(f"negport-{core}", workdir)
        shutil.rmtree(workdir, ignore_errors=True)
        self.artifacts.emit(c)

    def _run_runner_direct(self) -> None:
        """Runner-controls: same probes, no core — measures the harness."""
        assert self.artifacts is not None
        tests = set(self.cfg.tests)
        if "l1" in tests and self.cfg.l1_url:
            c = self._new_cell(None, "runner", "l1_http_direct", "runner")
            c["started_at"] = utc_iso()
            r = l1_fetch_direct(self.cfg.l1_url, timeout=self.cfg.timeout_l1,
                                insecure_endpoint=self.cfg.l1_insecure,
                                expect_substring=(self.cfg.l1_expect.encode()
                                                  if self.cfg.l1_expect else None))
            c["duration_ms"] = r.total_ms
            c["connect_ms"] = r.connect_ms
            c["tls_ms"] = r.tls_ms
            c["ttfb_ms"] = r.ttfb_ms
            c["bytes"] = r.bytes_body
            c["http_status"] = r.http_status
            c["latency_ms"] = r.ttfb_ms
            c["status"] = errors.PASS if r.ok else errors.FAIL
            c["error_class"] = r.error_class
            c["detail"] = r.detail or None
            if r.total_ms and r.bytes_body and r.total_ms > 0:
                c["throughput_mbps"] = round(
                    r.bytes_body * 8 / (r.total_ms / 1000.0) / 1e6, 3)
            self.artifacts.emit(c)

        if "l2" in tests and self.cfg.dns_server:
            dns = self.cfg.dns_server
            c = self._new_cell(None, "runner", "l2_dns_udp_direct", "runner")
            c["started_at"] = utc_iso()
            c["endpoint"] = f"dns://{mask_host(dns[0])}:{dns[1]}"
            r = l2_dns_udp_direct(dns, "origin.test")
            c["status"] = errors.PASS if r["ok"] else errors.FAIL
            c["error_class"] = r["error_class"]
            c["latency_ms"] = r.get("query_ms")
            c["detail"] = f"rcode={r['rcode_name']} answers={r['answers']}"
            self.artifacts.emit(c)
            c = self._new_cell(None, "runner", "l2_local_resolve", "runner")
            c["started_at"] = utc_iso()
            c["endpoint"] = "system:resolver"
            r = l2_local_resolve("localhost")
            c["status"] = errors.PASS if r["ok"] else errors.FAIL
            c["latency_ms"] = r.get("query_ms")
            c["detail"] = f"answers={r['answers']}"
            self.artifacts.emit(c)

        if "l4" in tests and self.cfg.l4_bin and self.cfg.l4_url:
            hits_fn = self.cfg.l4_hits or (lambda: 0)
            if self.cfg.l4_verify:
                c = self._new_cell(None, "runner", "l4_proxy_verify",
                                   "runner")
                c["started_at"] = utc_iso()
                c["endpoint"] = _masked_url(self.cfg.l4_url)
                v = l4_verify_proxy_honored(Path(self.cfg.l4_bin),
                                            self.cfg.l4_url, hits_fn,
                                            timeout=self.cfg.l4_timeout)
                c["status"] = errors.PASS if v["proxy_honored"] else errors.FAIL
                c["error_class"] = None if v["proxy_honored"] \
                    else errors.PROXY_FLAG_BYPASSED
                c["detail"] = f"{v['detail']} hits={v['hits_with_dead_proxy']}"
                c["exit_code"] = v.get("exit_code")
                self.artifacts.emit(c)
            c = self._new_cell(None, "runner", "l4_speedtest_direct",
                               "runner")
            c["started_at"] = utc_iso()
            c["endpoint"] = _masked_url(self.cfg.l4_url)
            r = l4_runner_direct(Path(self.cfg.l4_bin), self.cfg.l4_url,
                                 timeout=self.cfg.l4_timeout)
            c["status"] = errors.PASS if r.get("ok") else errors.FAIL
            c["duration_ms"] = r.get("duration_ms")
            c["latency_ms"] = r.get("latency_ms")
            c["jitter_ms"] = r.get("jitter_ms")
            c["throughput_mbps"] = r.get("dl_mbps")
            c["detail"] = (f"dl={r.get('dl_mbps')}Mbps ul={r.get('ul_mbps')}"
                           f"Mbps hits_direct")
            c["error_class"] = r.get("error_class")
            c["exit_code"] = r.get("exit_code")
            self.artifacts.emit(c)

        if "l5" in tests:
            origin = self.cfg.origin_url
            if not origin and self.cfg.l1_url:
                from urllib.parse import urlparse
                u = urlparse(self.cfg.l1_url)
                if u.hostname:
                    origin = f"{u.scheme or 'http'}://{u.hostname}:" \
                        f"{u.port or (443 if u.scheme == 'https' else 80)}"
            if origin:
                # direct (no-proxy) baseline: one 1MiB fetch
                c = self._new_cell(None, "runner", "l5_direct", "runner")
                c["started_at"] = utc_iso()
                c["endpoint"] = _masked_url(origin)
                r2 = l1_fetch_direct(origin + "/bytes/1048576",
                                     timeout=30.0)
                c["duration_ms"] = r2.total_ms
                c["bytes"] = r2.bytes_body
                c["ttfb_ms"] = r2.ttfb_ms
                c["direction"] = "down"
                c["status"] = errors.PASS if r2.ok else errors.FAIL
                c["error_class"] = r2.error_class
                if r2.total_ms and r2.bytes_body:
                    c["throughput_mbps"] = round(
                        r2.bytes_body * 8 / (r2.total_ms / 1000.0) / 1e6, 3)
                self.artifacts.emit(c)
