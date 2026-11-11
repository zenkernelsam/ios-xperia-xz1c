"""Archive the distinct panel run without overwriting the existing GPU PASS archive."""
import hashlib,json,os,shutil
from pathlib import Path
here=Path(__file__).resolve().parent
source=Path(os.environ['TEMP'])/'lilac-v724-program-name-panel-20261111-2120'
source=source.resolve();assert Path(os.environ['TEMP']).resolve() in source.parents
row=json.loads((source/'results.json').read_text(encoding='utf-8'))[-1]
assert row['simulated'] is False and row['artifact']['token']=='7db1ddfb37aac9eb'
assert row['artifact']['native_data_only'] is False and row['result']=='PASS'
target=here.parent/'evidence-20261111-v724-program-name-panel';assert not target.exists();target.mkdir()
files=[]
for f in sorted(source.rglob('*')):
    if not f.is_file():continue
    rel=f.relative_to(source);out=target/rel;out.parent.mkdir(parents=True,exist_ok=True)
    digest=hashlib.sha256(f.read_bytes()).hexdigest();shutil.copy2(f,out)
    assert hashlib.sha256(out.read_bytes()).hexdigest()==digest==hashlib.sha256(f.read_bytes()).hexdigest()
    files.append({'path':rel.as_posix(),'bytes':out.stat().st_size,'sha256':digest})
(target/'archive-manifest.json').write_text(json.dumps({'source':str(source),'files':files,
    'original_result':row['result'],'original_result_unchanged':True,'visual_ui_complete':False},indent=2)+'\n',encoding='utf-8')
print(json.dumps({'archive':str(target),'files':len(files),'bytes':sum(f['bytes'] for f in files)}))
