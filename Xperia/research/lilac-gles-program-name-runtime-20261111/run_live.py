"""Single Sony RAM-library trial using the existing owned return transport."""
import argparse,importlib.util,json,os,re,subprocess,sys
from pathlib import Path
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent;native_dir=here.parent/"lilac-loop-map-boundary-v724"
sys.path.insert(0,str(here));sys.path.insert(0,str(native_dir))
spec=importlib.util.spec_from_file_location("ram_trial_package",here/"package.py")
package=importlib.util.module_from_spec(spec);spec.loader.exec_module(package)
spec=importlib.util.spec_from_file_location("native_one_shot_ops",native_dir/"run_live.py")
old=importlib.util.module_from_spec(spec);spec.loader.exec_module(old)
from policy import Refuse,Decision

class RamPolicy(old.AdspPolicy):
    def __init__(self,*args):
        super().__init__(*args);self.gllib_failure=False;self.full_failure=False;self.frame_allocation_failure=False;self.surface_failure=False;self.initial_copy_failure=False;self.address_control_failure=False
    def feed(self,line,now):
        super().feed(line,now)
        if re.search(r"SWEET GLRAM: (inflate|mount) result=(-?[1-9]\d*)",line) or "SWEET GLRAM: refused " in line:
            self.gllib_failure=True
        if self.live and ("sweetgl: full selftest -> WRONG" in line or "sweetgl: full selftest no context" in line):
            self.full_failure=True
        if self.live and "sweetgl: full surface selftest -> WRONG" in line:self.surface_failure=True
        if self.live and re.search(r"sweetgl: surface initial copy .* result=-[1-9]",line):self.initial_copy_failure=True
        if self.live and re.search(r"sweetgl: address probe width=64 height=64 .* mismatches=[1-9]",line):self.address_control_failure=True
        if self.live and "sweetgl: caller selftest -> WRONG" in line:self.surface_failure=True
        if self.live and "sweetgl: copy refresh selftest -> WRONG" in line:self.surface_failure=True
        if self.live and "sweetgl: copy context selftest -> WRONG" in line:self.surface_failure=True
        if self.live and "sweetgl: bridge state selftest -> WRONG" in line:self.surface_failure=True
        if self.live and ("sweetgl: program life selftest -> WRONG" in line or "sweetgl: shader lifecycle capacity exhausted" in line):self.surface_failure=True
        if self.live and re.search(r"sweetgl: shader names context=\d+ fresh=1 reuse=0",line):self.surface_failure=True
        if self.live and re.search(r"sweetgl: program life pixels .*mismatches=[1-9]",line):self.surface_failure=True
        if self.live and re.search(r"sweetgl: bridge state step=.* mismatches=[1-9]",line):self.surface_failure=True
        if self.live and re.search(r"sweetgl: .*surface copy id=\d+ status=-",line):self.surface_failure=True
        if self.live and re.search(r"SWEET SURF CALLER CLOSE .*status=[1-9]",line):self.surface_failure=True
        if self.live and re.search(r"sweetgl: scatter bo new (5242880|12582912) failed:",line):
            self.frame_allocation_failure=True
    def decision(self,now):
        base=super().decision(now)
        if base.kind in ("STOP","REVISE"):return base
        if self.live and self.gllib_failure:return Decision("REVISE","RAM_LIBRARY_DELIVERY_FAILED")
        if self.live and self.frame_allocation_failure:return Decision("REVISE","GPU_FULL_FRAME_SCATTER_ALLOCATION_FAILED")
        if self.live and self.full_failure:return Decision("REVISE","GLES_FULL_CANVAS_READBACK_FAILED")
        if self.live and self.surface_failure:return Decision("REVISE","GPU_SURFACE_PIXEL_COHERENCE_FAILED")
        if self.live and self.initial_copy_failure:return Decision("REVISE","IOSURFACE_INITIAL_SNAPSHOT_FAILED")
        if self.live and self.address_control_failure:return Decision("REVISE","IOSURFACE_INITIAL_CONTROL_PIXELS_WRONG")
        return base

class RamOps(old.ObservationOps):policy_class=RamPolicy
class NativeDataOps(RamOps):
    def camera(self,directory):raise Refuse("DATA_ONLY_NO_VISUAL_UI_ACCEPTANCE")

def main():
    p=argparse.ArgumentParser();p.add_argument("--mode",choices=("cpu","gpu"),required=True);p.add_argument("--directory",required=True)
    p.add_argument("--live",action="store_true");p.add_argument("--verified-sony-only",action="store_true");p.add_argument("--native-data-only",action="store_true")
    p.add_argument("--private-evidence");p.add_argument("--ready-evidence");p.add_argument("--cpu-evidence");p.add_argument("--rpm-evidence")
    args=p.parse_args();m=package.contract()
    if not args.live:
        print(json.dumps({"offline":True,"mode":args.mode,"kernel_sha256":package.sha(package.kernel),"device_operations":0}));return 0
    assert args.verified_sony_only and args.private_evidence
    old.validate_binary(old.PATCH/"unlock/xperable.exe")
    package.completed(args.private_evidence,"private")
    if args.mode=="gpu":
        assert args.ready_evidence and args.cpu_evidence and args.rpm_evidence
        package.completed(args.ready_evidence,"ready");package.completed(args.cpu_evidence,"ramcpu")
        from verify_clock_evidence import verify as verify_clock
        clock=verify_clock(args.rpm_evidence)
    audit=subprocess.run(["ssh","-o","BatchMode=yes","-o","ConnectTimeout=8","ciscohe@192.168.68.54",
        "python3 Desktop/ios-xperia-xz1c/research/lilac-loop-map-boundary-v724/audit_sources.py"],capture_output=True,text=True,timeout=30)
    assert audit.returncode==0,audit.stdout+audit.stderr
    root=Path(args.directory).resolve();assert Path(os.environ["TEMP"]).resolve() in root.parents and not root.exists();root.mkdir()
    bundle=root/"runtime-artifact"
    command=[sys.executable,str(here/"package.py"),"--mode",args.mode,"--bundle",str(bundle),"--private-evidence",args.private_evidence]
    if args.native_data_only:command+=["--native-data-only"]
    if args.mode=="gpu":command+=["--ready-evidence",args.ready_evidence,"--cpu-evidence",args.cpu_evidence]
    packed=subprocess.run(command,capture_output=True,text=True);assert packed.returncode==0,packed.stdout+packed.stderr
    (root/"package.log").write_text(packed.stdout+packed.stderr,encoding="utf-8")
    catalog=json.loads((bundle/"artifacts.json").read_text(encoding="utf-8"));record=catalog["artifacts"][0]
    plan=json.loads((bundle/"probe-plan.json").read_text(encoding="utf-8"));old.validate_plan(plan);package.verify(record)
    assert plan["max_cycles"]==1
    (root/"source-audit.log").write_text(audit.stdout+audit.stderr,encoding="utf-8")
    if args.mode=="gpu":old.write_json(root/"clock-evidence.json",clock)
    journal,lock=old.Journal(root),old.LiveLock(root/"device.lock");ops=None
    try:
        kind=NativeDataOps if args.native_data_only else RamOps;ops=kind(journal,args.verified_sony_only)
        old.write_json(root/"owner.json",{"pid":os.getpid(),"run":str(root),"mode":"ram-"+args.mode,"artifact_id":record["id"],"max_cycles":1,"runtime_bundle":str(bundle)})
        print("RUN_DIR="+str(root),flush=True)
        print(json.dumps({"token":record["token"],"image_sha256":record["sha256"],"kernel_sha256":record["kernel_sha256"],"cmdline_bytes":record["cmdline_bytes"]}),flush=True)
        try:ready=old.require_current_fastboot(ops)
        except Refuse as error:
            old.write_json(root/"preboot-ready.json",{"result":"STOP_CURRENT_FASTBOOT_NOT_READY","error":str(error),"boot_dispatches":0})
            print(str(error),flush=True);return 1
        old.write_json(root/"preboot-ready.json",ready)
        rows=old.execute(plan,{record["id"]:record},ops,journal)
        print(json.dumps({"directory":str(root),"results":[{k:v for k,v in row.items() if k!="camera"} for row in rows]},indent=2),flush=True)
        return 0 if rows and rows[-1]["result"]=="PASS" else 1
    finally:
        if ops:ops.close()
        lock.close()
if __name__=="__main__":raise SystemExit(main())
