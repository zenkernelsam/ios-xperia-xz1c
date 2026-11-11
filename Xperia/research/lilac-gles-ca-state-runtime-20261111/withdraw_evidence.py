"""Prove real render AND the last current-boot close, independently of plan PASS."""
import argparse,hashlib,importlib.util,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location("v724_surface_evidence",here/"surface_evidence.py")
surface=importlib.util.module_from_spec(spec);spec.loader.exec_module(surface)
def verify(directory):
    root=Path(directory);render=surface.verify(root)
    row=json.loads((root/"results.json").read_text(encoding="utf-8"))[-1];a=row["artifact"]
    raw=(root/"cycle-01/serial.raw.log").read_bytes();assert hashlib.sha256(raw).hexdigest()==row["log_sha256"]
    text=raw.decode("ascii","replace")
    ack=list(re.finditer(r"SWEET LOOP ACK FASTBOOT token="+a["token"],text));assert len(ack)==1
    closed=list(re.finditer(r"SWEET SCATTER CLOSE owner=(\d+) live=(\d+) allocated=(\d+) released=(\d+) unmapped=(\d+) orphaned=(\d+) active=(\d+) root=(\d+) mapper=(\d+)",text))
    assert closed and closed[-1].start()>ack[0].start()
    last=closed[-1];values=list(map(int,last.groups()))
    owner,live,allocated,released,unmapped,orphaned,active,root_visible,mapper=values
    assert owner>0 and live==0 and allocated>0 and allocated==released and 0<unmapped<=allocated
    assert orphaned==active==root_visible==0 and mapper==1
    assert "SWEET SCATTER ORPHAN " not in text
    reset=text.index("SWEET LOOP RESET pon=0x06",ack[0].end());assert last.end()<reset
    report={**render,"actual_current_boot_retirement_complete":True,
        "final_close":{"owner":owner,"live":live,"allocated":allocated,"released":released,"unmapped":unmapped,
            "orphaned":orphaned,"active":active,"root_visible":root_visible,"mapper_state":mapper},
        "same_actual_frame_and_paired_close_return":True,"root_and_tlb_confirmation_required_by_actual_retirement_body":True,
        "new_map_and_submit_gate_unchanged":True,"body_proof_scope_not_full_panel_ui_or_fps":True}
    # The generic surface report deliberately makes no release claim. This
    # verifier adds actual final-close evidence for scatter objects only;
    # static GPU rings, firmware and the IOSurface arena have a separate life.
    report.pop("return_phase_all_resources_not_claimed_released",None)
    report["actual_scatter_objects_all_released"]=True
    report["all_system_gpu_reservations_released_not_verified"]=True
    return report
if __name__=="__main__":
    p=argparse.ArgumentParser();p.add_argument("directory");p.add_argument("--output");args=p.parse_args()
    report=verify(args.directory)
    if args.output:Path(args.output).write_text(json.dumps(report,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({key:report[key] for key in ("token","kernel_sha256","image_sha256","log_sha256","actual_current_boot_retirement_complete","final_close","return_seconds_with_health")},indent=2))
