"""clientbench CLI.

Subcommands:
  inventory      fetch + parse subscriptions, write node inventory only
  run            full harness: cores + L0 + L1 + artifacts
  selftest       offline E2E: local mock origin + fake local SS/peer node

All core binaries come from --*-bin flags; nothing is assumed or copied.
"""

from __future__ import annotations

import argparse
import json
import os
import sys
import time
from pathlib import Path

from . import __version__
from .models import Node, PROTO_SS
from .runner import (EXIT_CELLS_FAILED, EXIT_LEAK, EXIT_OK, EXIT_USAGE,
                     RunConfig, Runner)
from .secrets import Redactor, Secret
from .subscription.sources import collect


def _adapters(args) -> dict:
    from .cores.shadowcore import ShadowCoreAdapter
    from .cores.singbox import SingBoxAdapter
    from .cores.xray import XrayAdapter
    out = {}
    wanted = set((args.cores or "shadowcore,xray,sing-box").split(","))
    bins = {"shadowcore": args.shadowcore_bin,
            "xray": args.xray_bin,
            "sing-box": args.sing_box_bin}
    cls = {"shadowcore": ShadowCoreAdapter, "xray": XrayAdapter,
           "sing-box": SingBoxAdapter}
    for name in wanted:
        b = bins.get(name)
        if not b:
            print(f"[clientbench] no --{name.replace('-','_')}-bin given; "
                  f"core {name} skipped", file=sys.stderr)
            continue
        out[name] = cls[name](b)
    extra = getattr(args, "core_path", None) or []
    if extra:
        for ad in out.values():
            ad.add_path_extra(extra)
    return out


def _nodes_from_args(args, redactor: Redactor):
    from .pipeline import load_nodes
    sources, warnings = collect(
        cli_urls=args.subscription_url or [],
        secrets_file=args.secrets_file,
        content_files=args.subscription_file or [])
    if not sources and not args.emit_local_ss:
        return [], [], ["no_sources"]
    nodes, subs, w2 = load_nodes(sources, redactor,
                                 timeout=args.fetch_timeout)
    return nodes, subs, warnings + w2


def cmd_inventory(args) -> int:
    redactor = Redactor()
    nodes, subs, warnings = _nodes_from_args(args, redactor)
    out = Path(args.out or "artifacts/inventory")
    out.mkdir(parents=True, exist_ok=True)
    (out / "nodes.json").write_text(
        json.dumps([n.public() for n in nodes], ensure_ascii=False, indent=2),
        encoding="utf-8")
    (out / "subscriptions.json").write_text(
        json.dumps([s.public() for s in subs], ensure_ascii=False, indent=2),
        encoding="utf-8")
    print(f"[clientbench] nodes={len(nodes)} subs={len(subs)} -> {out}")
    for w in warnings:
        print(f"  warning: {w}", file=sys.stderr)
    return EXIT_OK


def _maybe_local_nodes(args, redactor: Redactor) -> list[Node]:
    """Synthesize local deterministic nodes for offline runs."""
    nodes: list[Node] = []
    if getattr(args, "emit_local_ss", None):
        parts = args.emit_local_ss.split(":")
        port = int(parts[0])
        password = parts[1] if len(parts) > 1 and parts[1] else "shadowcore-interop"
        method = parts[2] if len(parts) > 2 and parts[2] else "aes-256-gcm"
        n = Node(protocol=PROTO_SS, name="local-ss-fixture",
                 address="127.0.0.1", port=port, synthetic=True)
        n.password = Secret(password)
        n.method = method
        n.udp = True           # fixture peer forwards UDP
        n.finalize()
        nodes.append(n)
    return nodes


def cmd_doctor(args) -> int:
    """Preflight report: which configured cores can launch, and why not.

    Exit 0 when every supplied core is launchable; 1 when any binary is
    missing or fails its loader check. For missing DLLs we also search
    <ancestor>/.tools and print a copy-paste --core-path suggestion."""
    from .peinspect import suggest_runtime_dirs
    from .util import file_sha256
    adapters = _adapters(args)
    if not adapters:
        print("[clientbench] doctor needs at least one --*-bin",
              file=sys.stderr)
        return EXIT_USAGE
    all_ok = True
    for name, ad in adapters.items():
        exists = ad.bin_path.exists()
        ver = ad.version() if exists else ""
        pf = ad.preflight() if exists else {"ok": False,
                                            "error_class": "missing_binary"}
        ok = pf.get("ok", False)
        all_ok &= ok
        print(f"[doctor] {name}: {'ok' if ok else 'UNAVAILABLE'}")
        print(f"         bin={ad.bin_path}")
        if exists:
            print(f"         sha256={file_sha256(ad.bin_path)} "
                  f"version={ver!r}")
        if not ok:
            print(f"         exit={pf.get('exit_code')} "
                  f"{pf.get('winstatus') or ''} "
                  f"error_class={pf.get('error_class')}")
            missing = pf.get("missing_dlls") or []
            if missing:
                print(f"         missing_dlls={','.join(missing)}")
                sugg = suggest_runtime_dirs(ad.bin_path, missing)
                for dll, d in sugg.items():
                    print(f"         hint: {dll} found under {d}")
                if sugg:
                    dirs = ";".join(sorted(set(sugg.values())))
                    print(f"         retry with: --core-path \"{dirs}\"")
            elif pf.get("detail"):
                print(f"         detail={pf['detail']}")
    return EXIT_OK if all_ok else EXIT_CELLS_FAILED


def cmd_run(args) -> int:
    redactor = Redactor()
    adapters = _adapters(args)
    if not adapters:
        print("[clientbench] no adapters configured", file=sys.stderr)
        return EXIT_USAGE
    nodes, subs, warnings = _nodes_from_args(args, redactor)
    nodes += _maybe_local_nodes(args, redactor)
    for w in warnings:
        print(f"  warning: {w}", file=sys.stderr)

    tests = [t.strip() for t in (args.tests or "l0,l1").split(",")
             if t.strip()]
    if tests == ["all"]:
        tests = ["l0", "l1", "l2", "l3", "l4", "l5", "l6", "l7"]
    dns_server = None
    udp_target = None
    st_server = None
    if "l2" in tests and args.mock_dns:
        from .mock.dns_server import DnsServer
        dns_server = DnsServer().start()
    elif args.dns_server:
        h, _, p = args.dns_server.rpartition(":")
        dns_server = (h or "127.0.0.1", int(p))
    if "l6" in tests and args.mock_udp:
        from .mock.udp_echo import UdpEcho
        udp_target = UdpEcho().start()
    elif args.udp_echo:
        h, _, p = args.udp_echo.rpartition(":")
        udp_target = (h or "127.0.0.1", int(p))
    if "l4" in tests and args.speedtest_bin:
        if args.mock_speedtest:
            from .mock.speedtest_server import SpeedtestServer
            st_server = SpeedtestServer().start()

    cfg = RunConfig(
        adapters=adapters,
        tests=tests,
        l1_url=args.l1_url or "",
        l1_attempts=args.l1_attempts,
        l1_expect=args.l1_expect or "",
        l1_insecure=args.l1_insecure,
        timeout_socks=args.timeout_socks,
        timeout_l1=args.timeout_l1,
        seed=args.seed,
        sampler_ms=args.sampler_ms,
        keep_workdir=args.keep_workdir,
        max_cells=args.max_cells,
        run_negative=not args.no_negative,
        with_direct=not args.no_direct,
        with_runner_control=not args.no_runner_control,
        out_dir=Path(args.out),
        origin_url=args.origin_url or "",
        dns_server=(("127.0.0.1", dns_server.port)
                    if hasattr(dns_server, "port") else dns_server),
        l4_bin=Path(args.speedtest_bin) if args.speedtest_bin else None,
        l4_url=(st_server.url() if st_server else (args.speedtest_url or "")),
        l4_hits=(st_server.hit_count if st_server else None),
        l4_verify=not args.no_l4_verify,
        l4_timeout=args.l4_timeout,
        l5_size=args.l5_size,
        l5_warmup=args.l5_warmup,
        l5_runs=args.l5_runs,
        l5_concurrency=[int(x) for x in args.l5_concurrency.split(",")],
        l5_directions=[x.strip() for x in args.l5_directions.split(",")],
        l6_udp_target=(("127.0.0.1", udp_target.port)
                       if hasattr(udp_target, "port") else udp_target),
        l7_duration_s=args.l7_seconds,
        l7_concurrency=args.l7_concurrency,
        l7_interval_ms=args.l7_interval_ms,
    )
    try:
        runner = Runner(cfg, redactor)
        code = runner.run(nodes, subs)
    finally:
        for s in (dns_server, udp_target, st_server):
            if hasattr(s, "stop"):
                s.stop()
    print(f"[clientbench] run_id={runner.run_id} exit={code} "
          f"artifacts={runner.artifacts.dir if runner.artifacts else '?'}")
    return code


def cmd_selftest(args) -> int:
    """Offline E2E: mock stack (origin + DNS + UDP echo + speedtest)
    + local ss peers + given core binaries."""
    redactor = Redactor()
    adapters = _adapters(args)
    if not adapters:
        print("[clientbench] need at least one --*-bin", file=sys.stderr)
        return EXIT_USAGE
    from .mock.dns_server import DnsServer
    from .mock.http_origin import HttpOrigin
    from .mock.speedtest_server import SpeedtestServer
    from .mock.ss_peer import SsPeer
    from .mock.udp_echo import UdpEcho
    from .util import free_tcp_port

    tests = ([t.strip() for t in args.tests.split(",") if t.strip()]
             if args.tests else
             ["l0", "l1", "l2", "l3", "l5", "l6"])
    if tests == ["all"]:
        tests = ["l0", "l1", "l2", "l3", "l4", "l5", "l6", "l7"]
    if args.speedtest_bin and "l4" not in tests:
        tests.append("l4")
    if args.soak_seconds and "l7" not in tests:
        tests.append("l7")

    origin = HttpOrigin().start()
    dns = DnsServer().start()
    udp = UdpEcho().start()
    st = SpeedtestServer().start() if "l4" in tests and args.speedtest_bin \
        else None

    peer_path = getattr(args, "ss_peer_bin", None)
    peer = peer_udp = None
    nodes: list[Node] = []
    if peer_path and Path(peer_path).exists():
        peer = SsPeer(peer_path, port=free_tcp_port(), relay=True)
        peer.start()
        args.emit_local_ss = f"{peer.port}:shadowcore-interop:aes-256-gcm"
        if "l6" in tests or "l2" in tests:
            # REAL SS-UDP forwarder (the Go peer's -ss-udp only echoes).
            # Tunneled datagrams reach the declared target — DNS and echo
            # probes get genuine answers through the tunnel.
            from .mock.ss_udp import SsUdpForwarder, HAS_CRYPTO
            if HAS_CRYPTO:
                peer_udp = SsUdpForwarder(port=peer.port,
                                          password="shadowcore-interop")
                peer_udp.start()
            else:
                print("  warning: cryptography absent — tunneled UDP "
                      "cells will degrade", file=sys.stderr)
        nodes += _maybe_local_nodes(args, redactor)

    cfg = RunConfig(
        adapters=adapters, tests=tests,
        l1_url=origin.url("/ok"),
        l1_attempts=args.l1_attempts, l1_expect="SHADOWCORE_OK",
        timeout_socks=args.timeout_socks, timeout_l1=args.timeout_l1,
        seed=args.seed, out_dir=Path(args.out),
        dns_server=("127.0.0.1", dns.port),
        l6_udp_target=("127.0.0.1", udp.port),
        l4_bin=Path(args.speedtest_bin) if args.speedtest_bin else None,
        l4_url=st.url() if st else "",
        l4_hits=st.hit_count if st else None,
        l5_size=args.l5_size, l5_runs=args.l5_runs,
        l5_concurrency=[int(x) for x in args.l5_concurrency.split(",")],
        l5_directions=[x.strip() for x in args.l5_directions.split(",")],
        l7_duration_s=args.soak_seconds or 5.0,
    )
    runner = None
    try:
        runner = Runner(cfg, redactor)
        code = runner.run(nodes, [])
    finally:
        for s in (peer, peer_udp, origin, dns, udp, st):
            if s:
                s.stop()
    print(f"[clientbench] selftest run_id={runner.run_id if runner else '?'} "
          f"exit={code}")
    return code


def cmd_import_throughput(args) -> int:
    """Import sbench-style socks_core_throughput JSONL rows into a run.

    Default: a fresh run dir under --out (import provenance in manifest).
    With --into RUN_DIR: append rows to an existing run and regenerate
    its summaries. Exit 2 when any row was rejected — rejected lines are
    recorded in import-rejected.jsonl, never silently dropped."""
    from .artifacts import RunArtifacts
    from .external import import_jsonl
    from .util import file_sha256, utc_iso
    redactor = Redactor()
    files = [Path(f) for f in args.file]
    missing = [str(f) for f in files if not f.exists()]
    if missing:
        print(f"[clientbench] missing input: {missing}", file=sys.stderr)
        return EXIT_USAGE
    if args.into:
        art = RunArtifacts.attach(Path(args.into), redactor)
    else:
        run_id = args.run_id or _new_run_id()
        art = RunArtifacts(Path(args.out), run_id, redactor)
        art.write_manifest({
            "run_id": run_id, "started_at": utc_iso(),
            "kind": "external_import",
            "sources": [{"file": str(f), "sha256": file_sha256(f, 32)}
                        for f in files],
            "measurement_class": "socks_core_throughput",
        })
    total_ok, rejected = 0, []
    for f in files:
        ok, rej = import_jsonl(f, art, source_name=f.name)
        total_ok += ok
        rejected.extend(rej)
    if rejected:
        from .util import atomic_write_text
        atomic_write_text(art.dir / "import-rejected.jsonl",
                          "\n".join(json.dumps(r, ensure_ascii=False)
                                    for r in rejected) + "\n")
    art.finalize({"imported_rows": total_ok,
                  "rejected_rows": len(rejected)})
    print(f"[clientbench] imported {total_ok} rows, "
          f"rejected {len(rejected)} -> {art.dir}")
    for r in rejected[:10]:
        print(f"  rejected line {r['line']}: {'; '.join(r['errors'])}",
              file=sys.stderr)
    return EXIT_OK if not rejected else EXIT_USAGE


def cmd_capability_matrix(args) -> int:
    """core × protocol feasibility report — no protocol cell is run."""
    from .artifacts import RunArtifacts
    from .protomatrix import run_matrix, write_matrix_artifacts
    from .util import utc_iso
    redactor = Redactor()
    adapters = _adapters(args)
    if not adapters:
        print("[clientbench] need at least one --*-bin", file=sys.stderr)
        return EXIT_USAGE
    peers: dict[str, str] = {}
    for spec in args.peer or []:
        proto, _, hp = spec.partition("=")
        peers[proto.strip()] = hp.strip()
    run_id = args.run_id or _new_run_id()
    art = RunArtifacts(Path(args.out), run_id, redactor)
    art.write_manifest({
        "run_id": run_id, "started_at": utc_iso(),
        "kind": "capability_matrix",
        "cores": {n: {"bin": str(ad.bin_path),
                      "version": ad.version()} for n, ad in adapters.items()},
        "peers_declared": {k: v for k, v in peers.items()},
    })
    rows = run_matrix(adapters, peers, art)
    write_matrix_artifacts(art, rows, adapters)
    art.finalize({"capability_rows": len(rows)})
    print(f"[clientbench] capability-matrix run_id={run_id}")
    for r in rows:
        print(f"  {r['core']:<10} {r['protocol']:<7} {r['status']}"
              + (f"  ({r['error_class']})" if r.get("error_class") else ""))
    return (EXIT_CELLS_FAILED if any(r["status"] in ("fail", "timeout")
                                     for r in rows) else EXIT_OK)


def _new_run_id() -> str:
    from .util import rand_token
    return time.strftime("%Y%m%d-%H%M%S", time.gmtime()) \
        + f"-{rand_token(4).lower()}"


def build_parser() -> argparse.ArgumentParser:
    p = argparse.ArgumentParser(
        prog="clientbench",
        description="subscription-driven multi-core proxy client benchmark")
    p.add_argument("--version", action="version",
                   version=f"clientbench {__version__}")
    sub = p.add_subparsers(dest="cmd", required=True)

    def common(sp):
        sp.add_argument("--subscription-url", action="append",
                        help="subscription URL (repeatable); or SUBSCRIPTION_URL env")
        sp.add_argument("--secrets-file",
                        help="local ignored JSON {\"subscription_urls\":[...]}")
        sp.add_argument("--subscription-file", action="append",
                        help="raw subscription content file (tests/fixtures)")
        sp.add_argument("--fetch-timeout", type=float, default=20.0)
        sp.add_argument("--emit-local-ss",
                        help="synthesize local SS node 'PORT[:PASSWORD[:METHOD]]'")
        sp.add_argument("--cores", default="shadowcore,xray,sing-box",
                        help="comma list of cores to run")
        sp.add_argument("--core-path", action="append",
                        metavar="DIR",
                        help="prepend DIR to each core's child PATH "
                             "(runtime DLL discovery; repeatable). "
                             "Recorded in manifest env_path_extra")
        sp.add_argument("--shadowcore-bin", help="path to shadowcore.exe")
        sp.add_argument("--xray-bin", help="path to xray.exe")
        sp.add_argument("--sing-box-bin", dest="sing_box_bin",
                        help="path to sing-box.exe")
        sp.add_argument("--out", default="artifacts",
                        help="artifact root dir")

    sp = sub.add_parser("inventory", help="fetch+parse, no cores")
    common(sp)
    sp.set_defaults(fn=cmd_inventory)

    sp = sub.add_parser("run", help="run the harness")
    common(sp)
    sp.add_argument("--tests", default="l0,l1",
                    help="comma list: l0..l7, or 'all'")
    sp.add_argument("--l1-url", help="HTTP(S) endpoint fetched through SOCKS5")
    sp.add_argument("--l1-attempts", type=int, default=3)
    sp.add_argument("--l1-expect", help="substring the response must contain")
    sp.add_argument("--l1-insecure", action="store_true",
                    help="skip TLS verify for the endpoint")
    sp.add_argument("--origin-url",
                    help="origin base for l3/l5/l7 (default: l1-url origin)")
    sp.add_argument("--timeout-socks", type=float, default=8.0)
    sp.add_argument("--timeout-l1", type=float, default=15.0)
    sp.add_argument("--seed", type=int, default=42)
    sp.add_argument("--sampler-ms", type=float, default=150.0)
    sp.add_argument("--keep-workdir", action="store_true")
    sp.add_argument("--max-cells", type=int)
    sp.add_argument("--no-negative", action="store_true")
    sp.add_argument("--no-direct", action="store_true")
    sp.add_argument("--no-runner-control", action="store_true")
    # ---- L2 ----
    sp.add_argument("--dns-server", help="DNS mock 'host:port' for l2")
    sp.add_argument("--mock-dns", action="store_true",
                    help="stand up the built-in DNS mock for l2")
    # ---- L4 ----
    sp.add_argument("--speedtest-bin", help="path to speedtest-go binary")
    sp.add_argument("--speedtest-url", help="custom-url base for speedtest-go")
    sp.add_argument("--mock-speedtest", action="store_true",
                    help="stand up the local speedtest.net mock")
    sp.add_argument("--no-l4-verify", action="store_true",
                    help="skip the dead-proxy negative control")
    sp.add_argument("--l4-timeout", type=float, default=90.0)
    # ---- L5 ----
    sp.add_argument("--l5-size", type=int, default=1 << 20,
                    help="per-connection payload bytes (default 1MiB)")
    sp.add_argument("--l5-warmup", type=int, default=1)
    sp.add_argument("--l5-runs", type=int, default=7)
    sp.add_argument("--l5-concurrency", default="1,4,8")
    sp.add_argument("--l5-directions", default="down,up,duplex")
    # ---- L6 ----
    sp.add_argument("--udp-echo", help="UDP echo target 'host:port' for l6")
    sp.add_argument("--mock-udp", action="store_true",
                    help="stand up the built-in UDP echo for l6")
    # ---- L7 ----
    sp.add_argument("--l7-seconds", type=float, default=60.0)
    sp.add_argument("--l7-concurrency", type=int, default=1)
    sp.add_argument("--l7-interval-ms", type=float, default=250.0)
    sp.set_defaults(fn=cmd_run)

    sp = sub.add_parser("doctor",
                        help="preflight check: can each core launch?")
    common(sp)
    sp.set_defaults(fn=cmd_doctor)

    sp = sub.add_parser("selftest", help="offline E2E with local peers")
    common(sp)
    sp.add_argument("--ss-peer-bin",
                    help="path to local ss_server.exe/interop-peer.exe")
    sp.add_argument("--speedtest-bin",
                    help="path to speedtest-go binary (enables l4)")
    sp.add_argument("--tests", default="",
                    help="comma list (default l0,l1,l2,l3,l5,l6)")
    sp.add_argument("--l5-size", type=int, default=1 << 20)
    sp.add_argument("--l5-runs", type=int, default=3)
    sp.add_argument("--l5-concurrency", default="1,4")
    sp.add_argument("--l5-directions", default="down,up,duplex")
    sp.add_argument("--soak-seconds", type=float, default=0,
                    help=">0 enables l7 soak for N seconds")
    sp.add_argument("--l1-attempts", type=int, default=3)
    sp.add_argument("--timeout-socks", type=float, default=8.0)
    sp.add_argument("--timeout-l1", type=float, default=15.0)
    sp.add_argument("--seed", type=int, default=42)
    sp.set_defaults(fn=cmd_selftest)

    sp = sub.add_parser("import-throughput",
                        help="ingest socks_core_throughput JSONL rows "
                             "(merge contract §4)")
    sp.add_argument("--file", action="append", required=True,
                    help="JSONL file of sbench rows (repeatable)")
    sp.add_argument("--out", default="artifacts")
    sp.add_argument("--run-id", help="explicit run id for a fresh import")
    sp.add_argument("--into", metavar="RUN_DIR",
                    help="append into an existing run dir instead")
    sp.set_defaults(fn=cmd_import_throughput)

    sp = sub.add_parser("capability-matrix",
                        help="core × protocol feasibility report "
                             "(config validation only, no traffic)")
    common(sp)
    sp.add_argument("--peer", action="append",
                    help="declare a real peer endpoint 'proto=host:port' "
                         "(repeatable); without it the cell is "
                         "unavailable, not run")
    sp.add_argument("--run-id")
    sp.set_defaults(fn=cmd_capability_matrix)
    return p


def main(argv: list[str] | None = None) -> int:
    args = build_parser().parse_args(argv)
    return args.fn(args)
