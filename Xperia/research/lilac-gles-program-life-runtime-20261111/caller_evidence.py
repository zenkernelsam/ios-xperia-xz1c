"""Bind real full-frame caller sharing, original-VM removal and final release."""
import argparse,hashlib,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location("caller_retirement",here/"withdraw_evidence.py")
retirement=importlib.util.module_from_spec(spec);spec.loader.exec_module(retirement)
def only(pattern,text):
    matches=list(re.finditer(pattern,text));assert len(matches)==1,pattern;return matches[0]
def verify(directory):
    root=Path(directory);report=retirement.verify(root)
    row=json.loads((root/"results.json").read_text(encoding="utf-8"))[-1];a=row["artifact"]
    assert "ssca=1" in a["cmdline"]
    raw=(root/"cycle-01/serial.raw.log").read_bytes();assert hashlib.sha256(raw).hexdigest()==row["log_sha256"]
    text=raw.decode("ascii","replace")
    live=only(r"SWEET LOOP LIVE proto=1 token="+a["token"],text)
    ack=only(r"SWEET LOOP ACK FASTBOOT token="+a["token"],text)
    mutate=only(r"caller mutate id=(\d+) width=750 height=1624 pitch=3072 offset=128 requested=(0x[0-9a-f]+) returned=(0x[0-9a-f]+) before_wrong=1218000 before_hash=([0-9a-f]{16}) checked=1218000 mismatches=0 hash=([0-9a-f]{16}) after_create=1",text)
    ident=mutate[1];assert mutate[2]!=mutate[3] and (int(mutate[2],0)&16383)==(int(mutate[3],0)&16383)==128
    assert mutate[4]!=mutate[5]
    opened=only(r"SWEET SURF CALLER OPEN id="+ident+r" width=750 height=1624 bpr=3072 raw=4988928 offset=128 cover=4997120 required=4988856 status=0",text)
    sampler=only(r"caller surface sampler id="+ident+r" handle=(\d+) width=750 height=1624 pitch=3072 bytes=4988928 checked=1218000 mismatches=0 fbo=8cd5 linked=1 err=0 hash=ed689397267e7cf5",text)
    imported=only(r"actual surface import id="+ident+r" kr=0 count=3 handle="+sampler[1]+r" gpu=(0x[0-9a-f]+) bytes=4988928 ret=0",text)
    assert 0x40000000<=int(imported[1],0)<0x80000000 and int(imported[1],0)&16383==128
    writer=only(r"caller surface writer id="+ident+r" handle="+sampler[1]+r" width=750 height=1624 pitch=3072 checked=1218000 mismatches=0 fbo=8cd5 err=0 sync=0 lock=0 hash=93a9cad43faf6b45",text)
    original=only(r"caller original writer id="+ident+r" checked=1218000 mismatches=0 hash=93a9cad43faf6b45 source_vm_live=1",text)
    unmapped=only(r"caller source vm release id="+ident+r" bytes=4997120 result=0 held_surface=1 held_gpu=1",text)
    held=only(r"caller held sampler id="+ident+r" handle="+sampler[1]+r" width=750 height=1624 checked=1218000 mismatches=0 err=0 hash=ed689397267e7cf5 source_vm_released=1",text)
    end=only(r"caller selftest -> PASS phase=held_sampler",text)
    assert live.start()<opened.start()<mutate.start()<imported.start()<sampler.start()<writer.start()<original.start()<unmapped.start()<held.start()<end.start()<ack.start()
    closes=list(re.finditer(r"SWEET SURF CALLER CLOSE id=(\d+) bytes=(\d+) status=(\d+) released=(\d+) active=(\d+) outstanding=(\d+) retained=(\d+)",text))
    assert closes and any(m[1]==ident and m[3]=="0" and m[4]=="1" for m in closes)
    assert not re.search(r"SWEET SURF CALLER CLOSE .*status=[1-9]",text)
    last=closes[-1];assert last.start()>ack.start() and last.groups()[2:]==("0","1","0","0","0")
    reset=text.index("SWEET LOOP RESET pon=0x06",ack.end());assert last.end()<reset
    report.pop("full_later_shared_updates_and_caller_memory_alias_not_verified",None)
    report.update(actual_full_frame_caller_sharing_and_original_vm_lifetime_verified=True,
        caller_surface_id=int(ident),caller_gem_handle=int(sampler[1]),caller_gpu_logical_iova=imported[1],
        caller_source_mutation_after_create_pixels=1218000,caller_gpu_writeback_to_original_pixels=1218000,
        caller_after_source_vm_release_gpu_pixels=1218000,caller_all_checks_mismatches=0,
        final_caller_close={"id":int(last[1]),"bytes":int(last[2]),"status":0,"released":1,"active":0,"outstanding":0,"retained":0},
        all_caller_layouts_and_planes_not_verified=True,panel_ui_colour_fps_and_other_peripherals_not_verified=True)
    return report
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("directory");p.add_argument("--output");args=p.parse_args();r=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({k:r[k] for k in ("token","kernel_sha256","actual_full_frame_caller_sharing_and_original_vm_lifetime_verified","caller_surface_id","caller_all_checks_mismatches","final_caller_close","final_close","return_seconds_with_health")},indent=2))
