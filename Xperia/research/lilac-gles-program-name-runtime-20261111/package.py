"""Audited new RAM library delivery; original root and transport retained."""
import argparse,hashlib,importlib.util,json,os,secrets,struct,subprocess,sys,tempfile,zlib
from datetime import datetime,timezone
from pathlib import Path
sys.dont_write_bytecode=True
here=Path(__file__).resolve().parent;patch=here.parent.parent
native_dir=here.parent/"lilac-loop-map-boundary-v724"
library_dir=here.parent/"lilac-gles-program-name-reuse-20261111"
ram=library_dir/"ramfs-render"
sys.path.insert(0,str(native_dir))
spec=importlib.util.spec_from_file_location("current_native_package",native_dir/"package.py")
native=importlib.util.module_from_spec(spec);spec.loader.exec_module(native)
Artifact=native.Artifact;mkpayload=native.mkpayload;adt=native.adt
kernel=native.kernel;reference=native.reference;sha=native.sha

def ram_contract():
    m=json.loads((ram/"manifest.json").read_text(encoding="utf-8"))
    blob=(ram/"glram.zblob").read_bytes()
    assert sha(ram/"glram.zblob")==m["blob_sha256"] and len(blob)==m["blob_bytes"]<=8<<20
    magic,version,header,raw_bytes,packed_bytes,fnv=struct.unpack_from("<8sIIQQQ",blob)
    assert (magic,version,header,raw_bytes,packed_bytes)==(b"SGLZ0001",1,40,32<<20,len(blob)-40)
    decoder=zlib.decompressobj();data=decoder.decompress(blob[40:],(32<<20)+1)
    assert decoder.eof and not decoder.unused_data and not decoder.unconsumed_tail and len(data)==32<<20
    assert hashlib.sha256(data).hexdigest()==m["raw_image_sha256"]==sha(ram/"glram.raw")
    assert f"{fnv:016x}"==m["raw_image_fnv64"] and data[1024:1026]==b"H+"
    assert m["readonly_host_verified"] and m["original_v692_image_unchanged"]
    assert m["helper_sha256"]=="e65bdc7b70d098725918c637cc8cb1c25a8a544186d0f4468b399fda52024898"
    assert m["library_sha256"]==sha(library_dir/"ramfs/sweetgl.dylib")
    assert m["aliases"]["m"]["sha256"]==m["library_sha256"] and m["aliases"]["g"]["sha256"]==m["helper_sha256"]
    return m

def contract():
    native.contract()
    assert (library_dir/"build.rc").read_text().strip()=="0"
    m=ram_contract()
    s=json.loads((library_dir/"final-source-validation.json").read_text(encoding="utf-8"))
    assert s["actual_drm_adapter_and_new_sync_sanitized"] and s["actual_layout_pixel_hash_helpers_sanitized"]
    assert s["original_full_gles_selftest_body_unchanged"] and s["actual_stable_copy_core_and_gl_transfer_sanitized"]
    assert s["actual_initial_snapshot_body_sanitized"] and s["public_ios_vm_api"]
    assert s["fresh_seed_matches_actual_kernel_zero_init"]
    for name,digest in s["sources"].items():assert sha(library_dir/name)==digest,name
    assert b"sweetgl: full surface sampler" in (library_dir/"ramfs/sweetgl.dylib").read_bytes()
    assert b"sweetgl: surface props via=" in (library_dir/"ramfs/sweetgl.dylib").read_bytes()
    assert s["actual_fresh_private_shader_name_reuse_init_sanitized"]
    assert s["actual_shader_program_lifecycle_bodies_sanitized"]
    assert b"sweetgl: program life selftest ->" in (library_dir/"ramfs/sweetgl.dylib").read_bytes()
    assert s["actual_ca_context_state_and_gl_bind_bodies_sanitized"] and s["actual_shared_resource_cache_locked_bodies_sanitized"]
    assert b"sweetgl: bridge state selftest ->" in (library_dir/"ramfs/sweetgl.dylib").read_bytes()
    assert b"sweetgl: full selftest ->" in (library_dir/"sweetgl.normal.dylib").read_bytes()
    return m

def completed(directory,mode):
    root=Path(directory);row=json.loads((root/"results.json").read_text(encoding="utf-8"))[-1]
    a=row["artifact"];assert row["simulated"] is False and row["result"]=="PASS"
    assert a["version"]==724 and a["kernel_sha256"]==sha(kernel)
    assert row["boot_dispatches"]==row["reset_requests"]==1 and row["reset_ack"] and row["fastboot_returned"]
    wire=row["boot_wire"];assert wire["serial"]=="BH905ND69G" and wire["download_command_attempts"]==wire["boot_command_attempts"]==1 and wire["retries"]==0
    raw=(root/"cycle-01/serial.raw.log").read_bytes();assert hashlib.sha256(raw).hexdigest()==row["log_sha256"]
    returned=native.inspect_return(raw,a["token"],row["checkpoint_log_bytes"],require_drain=True)
    assert returned["complete"] and row["return_log_complete"]
    if mode in ("private","ready"):
        native.verify(a);assert "svmro="+("1" if mode=="private" else "7") in a["cmdline"]
        if mode=="private":native.verify_private(directory)
        else:assert b"SWEET SCATTER READY END result=0 context=1 identity=1 idle=1 input_bits=36 output_bits=36 native_probe=0" in raw
    elif mode=="ramcpu":
        verify(a);m=ram_contract()
        expected=f"SWEET GLRAM: library read=0 bytes={m['library_bytes']} fnv={m['library_fnv64']} ro=1"
        assert a["ram_trial_mode"]=="cpu" and expected.encode() in raw and b"SWEET GLRAM: inflate result=0" in raw
    return {"source":str(root),"kernel_sha256":a["kernel_sha256"],"log_sha256":row["log_sha256"],"normal_return":returned}

def blobs():return native.blobs()+[("GL-RAM-Z",str(ram/"glram.zblob"))]

def verify(record):
    m=contract();Artifact(record).validate()
    assert record["version"]==724 and record["kernel_sha256"]==sha(kernel) and record["ram_blob"]
    assert record["source_revision"]==sha(native_dir/"probe-source-audit.json")
    assert record["ram_library_sha256"]==m["library_sha256"] and record["ram_library_fnv64"]==m["library_fnv64"]
    assert record["ram_image_sha256"]==m["raw_image_sha256"] and record["ram_blob_sha256"]==m["blob_sha256"]
    assert record["surface_probe_schema"]==3 and record["ram_source_revision"]==sha(library_dir/"final-source-validation.json")
    assert record["runtime_package_sha256"]==sha(here/"package.py") and record["runtime_policy_sha256"]==sha(here/"run_live.py")
    opts=dict(w.split("=",1) for w in record["cmdline"].split() if "=" in w)
    assert opts["sweetloop"]==record["token"] and opts["sweetloopdrain"]==opts["sf2x"]=="1"
    assert opts["sweetfb_direct"]=="0" and opts["sweetfb_bootscan"]=="1" and opts["sweetfb_kick"]=="0" and opts["sweetgpuasync"]=="1"
    assert len(record["cmdline"].encode())<=607
    if record["ram_trial_mode"]=="cpu":
        assert opts["svmro"]=="1" and opts["sweetgpunorpm"]=="1" and "sweetenv" not in opts
    else:
        assert opts["svmro"]=="7" and opts["sweetgpuplan"]=="1" and "sweetgpunorpm" not in opts
        assert opts["ssca"]=="1"
        assert opts["sweetenv"]=="backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TRACE=1,SWEETGL_TEST=1;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1"
    raw=Path(record["image"]).read_bytes();assert sha(record["image"])==record["sha256"]
    ks,rs=struct.unpack_from("<I",raw,8)[0],struct.unpack_from("<I",raw,16)[0]
    off=4096+(ks+4095)//4096*4096;payload=raw[off:off+rs]
    assert hashlib.sha256(raw[4096:4096+ks]).hexdigest()==record["shim_sha256"]
    assert payload[72:680].split(b"\0",1)[0].decode()==record["cmdline"]
    rebuilt,_=mkpayload.build(str(kernel),str(reference),record["cmdline"],blobs=blobs());assert payload==rebuilt
    ao,an=struct.unpack_from("<QQ",payload,32);tree,_=adt.parse(payload[ao:ao+an])
    memory=next(c for c in next(c for c in tree.children if c.name=="chosen").children if c.name=="memory-map")
    count=struct.unpack_from("<I",payload,12)[0];virt,phys=struct.unpack_from("<Q",payload,16)[0],struct.unpack_from("<Q",payload,56)[0]
    segments=[struct.unpack_from("<QQQQ",payload,680+32*i) for i in range(count)];checks={}
    for name,file in blobs():
        pa,length=struct.unpack("<QQ",memory.prop(name));va=pa-phys+virt
        section=next(s for s in segments if s[0]<=va and va+length<=s[0]+s[3]);start=section[2]+va-section[0]
        actual=payload[start:start+length];assert actual==Path(file).read_bytes()
        checks[name]={"bytes":length,"sha256":hashlib.sha256(actual).hexdigest(),"pa":hex(pa)}
    memory.props=[entry for entry in memory.props if entry[0] not in checks];assert adt.serialize(tree)==reference.read_bytes()
    return {"kernel_sha256":record["kernel_sha256"],"image_sha256":record["sha256"],"full_payload_verified":True,
        "blobs":checks,"cmdline_bytes":len(record["cmdline"].encode()),"native_kernel_and_original_gl5_retained":True,
        "mode":record["ram_trial_mode"],"visual_ui_acceptance":False}

def main():
    p=argparse.ArgumentParser();p.add_argument("--mode",choices=("cpu","gpu"));p.add_argument("--bundle");p.add_argument("--audit")
    p.add_argument("--private-evidence");p.add_argument("--ready-evidence");p.add_argument("--cpu-evidence");p.add_argument("--native-data-only",action="store_true")
    args=p.parse_args();m=contract()
    if args.audit:
        record=json.loads(Path(args.audit).read_text(encoding="utf-8"))["artifacts"][0];print(json.dumps(verify(record)));return
    assert args.mode and args.bundle and args.private_evidence
    evidence={"private":completed(args.private_evidence,"private")}
    if args.mode=="gpu":
        assert args.ready_evidence and args.cpu_evidence
        evidence["ready"]=completed(args.ready_evidence,"ready");evidence["ramcpu"]=completed(args.cpu_evidence,"ramcpu")
        base=json.loads((patch/"research/evidence-20261108-v692-gpu/results.json").read_text(encoding="utf-8"))[-1]["artifact"]
    else:base=json.loads((Path(args.private_evidence)/"results.json").read_text(encoding="utf-8"))[-1]["artifact"]
    Artifact(base).validate()
    token=secrets.token_hex(8);change={"sweetloop":token,"sweetutc":str(int(datetime.now(timezone.utc).timestamp())),"sweetar":"300"}
    words=[]
    for word in base["cmdline"].split():
        key=word.split("=",1)[0]
        if args.mode=="gpu" and key=="sweetfbshot":continue
        if args.mode=="gpu" and key=="sweetenv":
            word="sweetenv=backboardd:DYLD_INSERT_LIBRARIES=/dev/sglram/m,SWEETGL_TRACE=1,SWEETGL_TEST=1;SpringBoard:DYLD_INSERT_LIBRARIES=/dev/sglram/g,GEO_FIX=1"
        elif key in change:word=key+"="+change[key]
        words.append(word)
    if args.mode=="gpu":words.extend(("svmro=7","ssca=1"))
    cmd=" ".join(words);assert len(cmd.encode())<=607,len(cmd.encode())
    bundle=Path(args.bundle).resolve();assert Path(os.environ["TEMP"]).resolve() in bundle.parents and not bundle.exists();bundle.mkdir()
    old=Path(base["image"]).read_bytes();ks=struct.unpack_from("<I",old,8)[0];shim=old[4096:4096+ks]
    payload,_=mkpayload.build(str(kernel),str(reference),cmd,blobs=blobs())
    temp=Path(tempfile.mkdtemp(prefix="lilac-v724-ram-pack-",dir=os.environ["TEMP"]));(temp/"shim.gz-dtb").write_bytes(shim);(temp/"payload").write_bytes(payload)
    image=here/"runtime-images"/("v724-ram-"+args.mode+"-"+token+".img");image.parent.mkdir(exist_ok=True);assert not image.exists()
    subprocess.run([sys.executable,str(patch/"research/repack_kernel_boot.py"),str(patch/"research/shim-4k-v338-el-secvid-boot-gzdtb.img"),str(temp/"shim.gz-dtb"),str(temp/"payload"),str(image)],check=True)
    record={**base,"id":"gles-initial-copy-seed0-"+args.mode,"version":724,"kernel_sha256":sha(kernel),"image":str(image),"sha256":sha(image),
        "token":token,"cmdline":cmd,"cmdline_bytes":len(cmd.encode()),"watchdog_seconds":300,"mode":args.mode,"ram_trial_mode":args.mode,"ram_blob":True,
        "source_revision":sha(native_dir/"probe-source-audit.json"),"native_data_only":args.native_data_only,
        "ram_library_sha256":m["library_sha256"],"ram_library_fnv64":m["library_fnv64"],"ram_image_sha256":m["raw_image_sha256"],"ram_blob_sha256":m["blob_sha256"],
        "runtime_package_sha256":sha(here/"package.py"),"runtime_policy_sha256":sha(here/"run_live.py"),"surface_probe_schema":3,"ram_source_revision":sha(library_dir/"final-source-validation.json"),
        "controller_sha256":sha(patch/"research/lilac-loop/controller.py"),"boot_sender_sha256":sha(patch/"research/lilac-loop/boot_once.py"),
        "return_evidence_sha256":sha(patch/"research/lilac-loop/return_evidence.py"),"requires_rpm_clock_evidence":args.mode=="gpu"}
    goals=["SWEET LOOP LIVE proto=1","SWEET RMI4: F12 page=","SWEET GLRAM: inflate result=0","SWEET GLRAM: mount result=0",
        f"SWEET GLRAM: library read=0 bytes={m['library_bytes']} fnv={m['library_fnv64']} ro=1"]
    if args.mode=="cpu":goals += [r"SWEET VM RO END snap=2 valid=1 .*writes=0 complete=1"]
    else:goals += [r"SWEET SCATTER READY END result=0 context=1 identity=1 idle=1 input_bits=36 output_bits=36 native_probe=0",
        r"sweetgl: scatter service ready chip=0x5040001 gmem=1048576",
        r"sweetgl: full triangle width=750 height=1624 bytes=4872000 checked=1215626 mismatches=0 fbo=8cd5 linked=1 err=0",
        r"sweetgl: full texture width=750 height=1624 bytes=4872000 checked=1218000 mismatches=0 linked=1 err=0 hash=ed689397267e7cf5",
        r"sweetgl: full selftest -> PASS",
        r"sweetgl: full surface sampler id=\d+ handle=\d+ width=750 height=1624 pitch=3072 bytes=4988928 checked=1218000 mismatches=0 fbo=8cd5 linked=1 err=0 hash=ed689397267e7cf5",
        r"sweetgl: full surface writer id=\d+ handle=\d+ width=750 height=1624 pitch=3072 checked=1218000 mismatches=0 fbo=8cd5 err=0 sync=0 lock=0",
        r"sweetgl: full surface selftest -> PASS phase=writer",
        r"sweetgl: address probe width=64 height=64 pitch=256 .* lock=0 layout=1 checked=4096 mismatches=0",
        r"sweetgl: surface initial copy id=\d+ width=64 height=64 bpe=4 pitch=256 bytes=16384 source_nonzero=\d+ read=0 write=0 lock=0 unlock=0 attempted=f result=0"]
    if args.mode=="gpu":goals += [
        r"sweetgl: caller mutate id=\d+ width=750 height=1624 .*before_wrong=1218000 .*checked=1218000 mismatches=0 .*after_create=1",
        r"sweetgl: caller surface sampler id=\d+ handle=\d+ width=750 height=1624 .*checked=1218000 mismatches=0 .*hash=ed689397267e7cf5",
        r"sweetgl: caller original writer id=\d+ checked=1218000 mismatches=0 hash=93a9cad43faf6b45 source_vm_live=1",
        r"sweetgl: caller source vm release id=\d+ bytes=4997120 result=0 held_surface=1 held_gpu=1",
        r"sweetgl: caller held sampler id=\d+ handle=\d+ width=750 height=1624 checked=1218000 mismatches=0 err=0 hash=ed689397267e7cf5 source_vm_released=1",
        r"sweetgl: caller selftest -> PASS phase=held_sampler"]
    if args.mode=="gpu":goals += [
        r"sweetgl: copy refresh case -> PASS width=256 height=1 bpe=2 pitch=672 phase=complete uploads=4",
        r"sweetgl: copy refresh case -> PASS width=60 height=60 bpe=4 pitch=240 phase=complete uploads=4",
        r"sweetgl: copy refresh case -> PASS width=22 height=27 bpe=4 pitch=88 phase=complete uploads=4",
        r"sweetgl: copy refresh selftest -> PASS"]
    if args.mode=="gpu":goals += [r"sweetgl: copy context selftest -> PASS",
        r"sweetgl: copy storage case id=\d+ images=1 subimages=3"]
    if args.mode=="gpu":goals += [r"sweetgl: bridge state selftest -> PASS"]
    if args.mode=="gpu":goals += [r"sweetgl: program life selftest -> PASS cycles=160 draws=320 pixels=20480 max_shaders=1 max_programs=1 extra_draws=4"]
    plan={"target_serial":"BH905ND69G","pon_route":6,"max_cycles":1,"budget_seconds":480,"camera_required":not args.native_data_only,
        "steps":[{"artifact_id":record["id"],"observe_seconds":240,"stable_seconds":30,"return_seconds":120,"goals":goals,"return_evidence":"final-drain","on_pass":"stop","on_failure":"stop"}]}
    for name,value in (("artifacts.json",{"target_serial":"BH905ND69G","pon_route":6,"artifacts":[record]}),("probe-plan.json",plan),
        ("probe-image-audit.json",verify(record)),("prerequisites.json",evidence)):
        (bundle/name).write_text(json.dumps(value,indent=2)+"\n",encoding="utf-8")
    print(json.dumps({"mode":args.mode,"token":token,"image_sha256":record["sha256"],"kernel_sha256":sha(kernel),"cmdline_bytes":len(cmd.encode())}))
if __name__=="__main__":main()
