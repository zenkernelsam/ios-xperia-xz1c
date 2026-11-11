"""Verify actual owned-storage operation counts and independent-context results."""
import argparse,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location("dynamic_pixels",here/"refresh_evidence.py")
dynamic=importlib.util.module_from_spec(spec);spec.loader.exec_module(dynamic)
def only(pattern,text):
    matches=list(re.finditer(pattern,text));assert len(matches)==1,pattern;return matches[0]
def verify(directory,component_only=False):
    root=Path(directory);report=dynamic.verify(root,component_only)
    row=json.loads((root/"results.json").read_text(encoding="utf-8"))[-1];a=row["artifact"]
    text=(root/"cycle-01/serial.raw.log").read_bytes().decode("ascii","replace")
    live=text.index("SWEET LOOP LIVE proto=1 token="+a["token"]);ack=text.index("SWEET LOOP ACK FASTBOOT token="+a["token"])
    scope=text[live:ack];case_counts=[];common_context=None
    for case in report["refresh_cases"]:
        ident=str(case["id"]);context=None
        for phase in range(4):
            operation=only(r"copy storage id="+ident+r" phase="+str(phase)+r" context=(\d+) images=1 subimages="+str(phase)+r" uploads="+str(phase+1),scope)
            assert int(operation[1])>0
            context=context or int(operation[1]);assert context==int(operation[1])
        assert only(r"copy storage case id="+ident+r" images=1 subimages=3",scope)
        common_context=common_context or context;assert context==common_context
        case_counts.append({"surface_id":case["id"],"context":context,"images":1,"subimages":3})
    steps=[];owner_a=owner_b=texture=None;last_position=-1
    for step in range(4):
        hash_value=dynamic.expected_hash(8,8,4,2 if step==3 else 1)
        record=only(r"copy context step="+str(step)+r" context=(\d+) texture=(\d+) images=1 subimages="+str(int(step==3))+r" uploads="+str(step+1)+r" checked=64 mismatches=0 fbo=8cd5 err=0 hash="+hash_value,scope)
        assert record.start()>last_position;last_position=record.end()
        owner=int(record[1]);name=int(record[2]);assert owner>0 and name>0
        if step==0:owner_a=owner;texture=name
        elif step==1:owner_b=owner;assert owner_b!=owner_a and name==texture
        else:assert owner==owner_a and name==texture
        steps.append({"step":step,"context":owner,"texture":name,"images":1,"subimages":int(step==3),"checked":64,"mismatches":0,"hash":hash_value})
    assert "copy context selftest -> PASS" in scope and "copy context selftest -> WRONG" not in text
    report.update(actual_owned_texture_storage_reuse_verified=True,actual_different_context_same_texture_name_verified=True,
        dynamic_storage_counts=case_counts,texture_image_definitions=3,texture_subimage_updates=9,
        context_switch_steps=steps,physical_allocation_reduction_or_ui_fps_not_inferred=True,
        ca_all_context_and_thread_state_not_verified=True)
    return report
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("directory");p.add_argument("--output");p.add_argument("--component-only",action="store_true");args=p.parse_args();r=verify(args.directory,args.component_only)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({k:r[k] for k in ("token","kernel_sha256","actual_owned_texture_storage_reuse_verified",
        "texture_image_definitions","texture_subimage_updates","dynamic_storage_counts","context_switch_steps",
        "final_caller_close","final_close","return_seconds_with_health") if k in r},indent=2))
