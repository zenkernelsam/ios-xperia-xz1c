"""Verify changed/unchanged native GPU pixels with an independent pattern hash."""
import argparse,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location("full_caller_evidence",here/"caller_evidence.py")
caller=importlib.util.module_from_spec(spec);spec.loader.exec_module(caller)
def expected_hash(width,height,bpe,phase):
    value=14695981039346656037
    for y in range(height):
        for x in range(width):
            if bpe==2:
                light=(x*17+phase*59+3)&255;pixels=(light,light,light,(x*7+phase*43+31)&255)
            else:pixels=((x*3+y*5+phase*37)&255,(x*11+y*7+phase*53)&255,(x*13+y*17+phase*71)&255,(x+y+phase*19+127)&255)
            for p in pixels:value=((value^p)*1099511628211)&0xffffffffffffffff
    return f"{value:016x}"
def only(pattern,text):
    matches=list(re.finditer(pattern,text));assert len(matches)==1,pattern;return matches[0]
def verify(directory,component_only=False):
    root=Path(directory)
    report=caller.retirement.surface.verify(root) if component_only else caller.verify(root)
    if component_only:report["component_only_pixels_not_resource_acceptance"]=True
    row=json.loads((root/"results.json").read_text(encoding="utf-8"))[-1];a=row["artifact"]
    text=(root/"cycle-01/serial.raw.log").read_bytes().decode("ascii","replace")
    live=text.index("SWEET LOOP LIVE proto=1 token="+a["token"]);ack=text.index("SWEET LOOP ACK FASTBOOT token="+a["token"])
    scope=text[live:ack];cases=[]
    for width,height,bpe,pitch,raw in ((256,1,2,672,512),(60,60,4,240,14400),(22,27,4,88,2376)):
        frames=[];ident=None;previous_seed=None;previous_pos=-1
        for phase in range(4):
            match=only(r"copy refresh draw id=(\d+) width="+str(width)+r" height="+str(height)+r" bpe="+str(bpe)+r" pitch="+str(pitch)+r" raw="+str(raw)+r" phase="+str(phase)+r" seed=(\d+) uploads="+str(phase+1)+r" checked="+str(width*height)+r" mismatches=0 fbo=8cd5 err=0 hash=([0-9a-f]{16}) source_vm_released="+str(phase==3 and 1 or 0),scope)
            ident=ident or match[1];assert ident==match[1] and match.start()>previous_pos
            seed=int(match[2]);assert previous_seed is None or previous_seed!=seed
            expected=expected_hash(width,height,bpe,phase);assert match[3]==expected
            unchanged=only(r"copy refresh unchanged id="+ident+r" phase="+str(phase)+r" seed="+str(seed)+r" uploads="+str(phase+1)+r" result=1 checked="+str(width*height)+r" mismatches=0 err=0 hash="+expected,scope)
            assert match.start()<unchanged.start()
            if phase==3:
                release=only(r"copy refresh source release id="+ident+r" width="+str(width)+r" height="+str(height)+r" bytes=16384 result=0 held_surface=1 held_copy=1",scope)
                assert previous_pos<release.start()<match.start()
            frames.append({"phase":phase,"seed":seed,"uploads":phase+1,"pixels":width*height,"mismatches":0,"hash":expected,"unchanged_skip_verified":True})
            previous_seed=seed;previous_pos=unchanged.end()
        end=only(r"copy refresh case -> PASS width="+str(width)+r" height="+str(height)+r" bpe="+str(bpe)+r" pitch="+str(pitch)+r" phase=complete uploads=4",scope)
        assert previous_pos<end.start()
        assert re.search(r"SWEET SURF CALLER OPEN id="+ident+r" width="+str(width)+r" height="+str(height)+r" bpr="+str(pitch)+r" raw="+str(raw)+r" offset=0 cover=16384 required="+str(raw)+r" status=0",scope)
        cases.append({"id":int(ident),"width":width,"height":height,"bpe":bpe,"pitch":pitch,"raw_bytes":raw,"frames":frames,"source_vm_release_verified":True})
    assert "copy refresh selftest -> PASS" in scope and "copy refresh selftest -> WRONG" not in text
    report.update(actual_dynamic_small_surface_refresh_verified=True,actual_unchanged_seed_skips_upload=True,
        actual_copy_after_original_vm_release_verified=True,refresh_cases=cases,
        shared_production_snapshot_and_gl_transfer_core=True,panel_ui_colour_fps_not_verified=True)
    return report
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("directory");p.add_argument("--output");args=p.parse_args();r=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({k:r[k] for k in ("token","kernel_sha256","actual_dynamic_small_surface_refresh_verified","actual_unchanged_seed_skips_upload","refresh_cases","final_caller_close","final_close","return_seconds_with_health")},indent=2))
