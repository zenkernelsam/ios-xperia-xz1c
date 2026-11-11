import argparse,hashlib,json,os,shutil
from pathlib import Path
p=argparse.ArgumentParser();p.add_argument("--source",required=True);p.add_argument("--label",choices=("cpu","gpu"),required=True);args=p.parse_args()
here=Path(__file__).resolve().parent;source=Path(args.source).resolve()
assert Path(os.environ["TEMP"]).resolve() in source.parents
row=json.loads((source/"results.json").read_text(encoding="utf-8"))[-1];a=row["artifact"]
assert row["simulated"] is False and a["version"]==724 and a["ram_blob"] and a["ram_trial_mode"]==args.label
assert row["boot_dispatches"] in (0,1) and row["reset_requests"] in (0,1)
if row.get("log_sha256"):assert hashlib.sha256((source/"cycle-01/serial.raw.log").read_bytes()).hexdigest()==row["log_sha256"]
target=here.parent/("evidence-20261111-v724-program-name-"+args.label);assert not target.exists();target.mkdir()
files=[]
for f in sorted(source.rglob("*")):
    if not f.is_file():continue
    rel=f.relative_to(source);out=target/rel;out.parent.mkdir(parents=True,exist_ok=True)
    digest=hashlib.sha256(f.read_bytes()).hexdigest();shutil.copy2(f,out)
    assert digest==hashlib.sha256(f.read_bytes()).hexdigest()==hashlib.sha256(out.read_bytes()).hexdigest()
    files.append({"path":rel.as_posix(),"bytes":out.stat().st_size,"sha256":digest})
(target/"archive-manifest.json").write_text(json.dumps({"source":str(source),"files":files,
    "original_result":row["result"],"original_result_unchanged":True,"not_visual_ui_or_fps_acceptance":True},indent=2)+"\n",encoding="utf-8")
print(json.dumps({"archive":str(target),"files":len(files),"bytes":sum(f["bytes"] for f in files),"result":row["result"]}))
