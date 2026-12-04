"""Decode current-LIVE lane observations; no epoch, IO lease or optical proof."""
import argparse
import binascii
import hashlib
import json
import re
import sys
from pathlib import Path


RECORDS=(
 re.compile(r'(SWEET WLED LANES BEGIN token=([0-9a-f]{16}) id=1 revision=1 roots=2 read_only=1)(?: wire_crc=([0-9a-f]{8}))?(?=\r?\n|$)'),
 re.compile(r'(SWEET WLED LANES STATE token=([0-9a-f]{16}) id=1 root=(\d+) ppid=([0-9a-f]{3}) result=(-?\d+) matches=(\d+) selected=(\d+))(?: wire_crc=([0-9a-f]{8}))?(?=\r?\n|$)'),
 re.compile(r'(SWEET WLED LANES ITEM token=([0-9a-f]{16}) id=1 root=(\d+) index=(\d+) apid=(\d+) map=([0-9a-f]{8}) owner=([0-9a-f]{8}) obs=([01]) wr=([01]) poison=([01]))(?: wire_crc=([0-9a-f]{8}))?(?=\r?\n|$)'),
 re.compile(r'(SWEET WLED LANES END token=([0-9a-f]{16}) id=1 result=([01]) roots=2 epoch=0 write_lease=0)(?: wire_crc=([0-9a-f]{8}))?(?=\r?\n|$)'))


def inspect_scope(scope,token):
    events=sorted((m.start(),kind,m) for kind,p in enumerate(RECORDS) for m in p.finditer(scope))
    if len(events)!=scope.count('SWEET WLED LANES '):raise ValueError('Unknown or truncated lane record')
    begun=ended=False;roots={};current=None
    for _,kind,m in events:
        wire_crc=m.group(m.lastindex) if m.group(m.lastindex) is not None and m.re.groups==m.lastindex else None
        if wire_crc is not None:
            if not m[1].isascii() or binascii.crc32(m[1].encode('ascii'))!=int(wire_crc,16):raise ValueError('Lane record wire_crc mismatch')
        if m[2]!=token:raise ValueError('Foreign token')
        if ended:raise ValueError('Record after END')
        if kind==0:
            if begun:raise ValueError('Repeated BEGIN')
            begun=True;continue
        if not begun:raise ValueError('Record before BEGIN')
        if kind==1:
            if current is not None and len(roots[current]['lanes'])!=roots[current]['matches']:raise ValueError('Incomplete prior root')
            index,ppid,result,count,selected=int(m[3]),int(m[4],16),int(m[5]),int(m[6]),int(m[7])
            if index!=len(roots) or index>=2 or ppid!=(0x3d8 if index==0 else 0x3d9) or not 0<=count<=4:
                raise ValueError('Root identity/order/bounds changed')
            if result not in (0,-1) or (result and (count or selected!=65535)):raise ValueError('Failed state has data')
            if not count and selected!=65535:raise ValueError('Empty state has selected lane')
            roots[index]=dict(ppid=ppid,result=result,matches=count,selected=selected,lanes=[]);current=index
        elif kind==2:
            root,index,apid=int(m[3]),int(m[4]),int(m[5]);mapping,owner=int(m[6],16),int(m[7],16)
            if root!=current or root not in roots:raise ValueError('ITEM before current STATE')
            state=roots[root];lanes=state['lanes']
            if state['result'] or index!=len(lanes) or index>=state['matches'] or apid>=512 or not mapping or ((mapping>>8)&0xfff)!=state['ppid']:
                raise ValueError('Lane identity/order/bounds changed')
            if lanes and apid<=lanes[-1]['apid']:raise ValueError('APID order changed')
            lanes.append(dict(apid=apid,map_word=mapping,owner_word=owner,owner_EE=owner&7,
                              observer_mapped=bool(int(m[8])),writer_mapped=bool(int(m[9])),poisoned=bool(int(m[10]))))
        else:
            if len(roots)!=2 or any(len(r['lanes'])!=r['matches'] for r in roots.values()):raise ValueError('Missing roots/lanes at END')
            failed=any(r['result'] for r in roots.values())
            if int(m[3])!=int(failed):raise ValueError('END result changed')
            for r in roots.values():
                if r['lanes']:
                    selected=r['lanes'][0]['apid']
                    for lane in r['lanes']:
                        if lane['owner_EE']==0:selected=lane['apid']
                    if r['selected']!=selected:raise ValueError('Original selector result changed')
            ended=True
    if not ended:raise ValueError('Missing END')
    return dict(roots=list(roots.values()),both_queries_succeeded=not any(r['result'] for r in roots.values()),
                complete_record_framing_checked=True,no_epoch_or_retained_write_lease=True,
                does_not_prove_backlight_writes_or_optics=True)


def inspect(text,token):
    if not isinstance(token,str) or not re.fullmatch('[0-9a-f]{16}',token):raise ValueError('Invalid current token')
    live=list(re.finditer(re.escape('SWEET LOOP LIVE proto=1 token='+token)+r'(?=\s|$)',text))
    ack=list(re.finditer(re.escape('SWEET LOOP ACK FASTBOOT token='+token)+r'(?=\s|$)',text))
    if len(live)!=1 or len(ack)!=1 or live[0].start()>=ack[0].start():raise ValueError('Need one exact LIVE before ACK')
    scope=text[live[0].start():ack[0].start()]
    result=inspect_scope(scope,token)
    frames=list(re.finditer(re.escape('SWEET SCREEN END token='+token)+r' id=1 encoded=(\d+) blocks=(\d+) raw_fnv=([0-9a-f]{16}) enc_crc=([0-9a-f]{8}) complete=1',scope))
    if len(frames)!=1 or not int(frames[0][1]) or not int(frames[0][2]) or frames[0].start()>=scope.index('SWEET WLED LANES BEGIN '):
        raise ValueError('Need completed first-frame boundary before lane observations')
    result.update(frame_end_boundary_checked=True,frame_bytes_not_verified_here=True,post_ACK_excluded=True)
    return result


def wait_for_lanes(read_tail, worker_alive, check_stop, token, deadline, clock, sleep):
    pending = b""
    after_end = False
    frame_end = f"SWEET SCREEN END token={token} id=1 ".encode("ascii")
    lanes_end = f"SWEET WLED LANES END token={token} id=1 ".encode("ascii")
    while True:
        check_stop()
        chunk = read_tail()
        if chunk:
            pending += chunk
            while b"\n" in pending:
                line, pending = pending.split(b"\n", 1)
                if frame_end in line:
                    after_end = True
                elif after_end and lanes_end in line:
                    return "observed"
        if clock() >= deadline:
            return "timeout"
        if not worker_alive():
            return "worker_exited"
        sleep(0.05)


def inspect_run(directory, expected_artifact_sha256):
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    from diagnostic_candidate import WLED_LANE_KERNEL_SHA, WLED_LANE_VERSION
    from lilac_wled_evidence import decode_sample
    from trial_evidence import verify as verify_trial

    root = Path(directory).resolve()
    rows = json.loads((root / "results.json").read_bytes())
    if len(rows) != 1:
        raise ValueError("WLED lane attribution requires a single recorded trial")
    artifact = rows[0]["artifact"]
    if (artifact["version"], artifact["kernel_sha256"], artifact["sha256"]) != (
        WLED_LANE_VERSION, WLED_LANE_KERNEL_SHA, expected_artifact_sha256
    ):
        raise ValueError("WLED lane report is not bound to the exact observation artifact")
    private = verify_trial(root, "private", WLED_LANE_KERNEL_SHA, WLED_LANE_VERSION)
    if private["image_sha256"] != expected_artifact_sha256:
        raise ValueError("WLED lane report image_sha256 mismatch")
    raw = (root / "cycle-01/serial.raw.log").read_bytes()
    if hashlib.sha256(raw).hexdigest() != private["log_sha256"]:
        raise ValueError("Raw log changed after trial verification")
    text = raw.decode("ascii", "replace")
    lanes = inspect(text, private["token"])
    live_idx = text.index(f"SWEET LOOP LIVE proto=1 token={private['token']}")
    ack_idx = text.index(f"SWEET LOOP ACK FASTBOOT token={private['token']}")
    sample_lines = [line for line in text[live_idx:ack_idx].splitlines() if "SWEET WLED SAMPLE" in line]
    sample = decode_sample(sample_lines[0], private["token"]) if len(sample_lines) == 1 else None
    by_ppid = {f"0x{r['ppid']:03x}": r for r in lanes["roots"]}
    sink = by_ppid.get("0x3d9", {})
    sink_lanes = sink.get("lanes", [])
    selected_sink = next((l for l in sink_lanes if l["apid"] == sink.get("selected")), None)
    stage2_ready = bool(
        lanes["both_queries_succeeded"]
        and selected_sink is not None
        and selected_sink["owner_EE"] == 0
        and not selected_sink["poisoned"]
    )
    return dict(
        version=WLED_LANE_VERSION,
        token=private["token"],
        kernel_sha256=private["kernel_sha256"],
        image_sha256=private["image_sha256"],
        raw_sha256=private["log_sha256"],
        original_trial_result=rows[0]["result"],
        wled_sample=sample,
        wled_lanes=lanes,
        stage2_gate=dict(
            sink_0x3d9_selected=selected_sink,
            stage2_direct_eligible=stage2_ready,
            verdict="PASS_STAGE2_ELIGIBLE" if stage2_ready else "HOLD_FOR_ARBITER_AUDIT",
        ),
        optical_panel_verified=False,
        device_operations=0,
    )


def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--directory", required=True)
    ap.add_argument("--image-sha256", required=True)
    ap.add_argument("--output", required=True)
    args = ap.parse_args()
    report = inspect_run(args.directory, args.image_sha256)
    out = Path(args.output).resolve()
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(report, indent=2) + "\n", encoding="utf-8")
    print(json.dumps(report, indent=2))


if __name__ == "__main__":
    main()
