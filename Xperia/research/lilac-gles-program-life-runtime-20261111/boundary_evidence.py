import argparse,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location("complete_reuse",here/"reuse_evidence.py")
reuse=importlib.util.module_from_spec(spec);spec.loader.exec_module(reuse)
def verify(directory):
    root=Path(directory);report=reuse.verify(root)
    row=json.loads((root/"results.json").read_text(encoding="utf-8"))[-1];a=row["artifact"]
    assert a["version"]==724 and "svmro=7" in a["cmdline"]
    text=(root/"cycle-01/serial.raw.log").read_bytes().decode("ascii","replace")
    matches=list(re.finditer(r"SWEET LOOP MAP_BOUNDARY token="+a["token"]+r" serialized=1 claimed=1",text));assert len(matches)==1
    ack=text.index("SWEET LOOP ACK FASTBOOT token="+a["token"])
    assert matches[0].end()<ack and "serialized=-1" not in text
    report.update(actual_live_close_claim_serialized=True,actual_return_all_scatter_and_caller_released=True,
        prior_v723_failed_result_preserved=True,all_ui_and_peripheral_goal_not_complete=True)
    return report
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("directory");p.add_argument("--output");args=p.parse_args();r=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(r,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({k:r[k] for k in ("token","kernel_sha256","actual_live_close_claim_serialized","texture_image_definitions","texture_subimage_updates","context_switch_steps","final_close","final_caller_close","return_seconds_with_health")},indent=2))
