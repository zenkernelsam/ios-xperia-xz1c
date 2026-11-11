"""Bind completed stage SHAs and preserve the actual component result in Mac NOTES."""
import hashlib,json,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent;patch=here.parent.parent
actual=json.loads((here/'state-actual-evidence.json').read_text(encoding='utf-8'))
stages=[]
for mode in ('cpu','gpu'):
    archive=here.parent/('evidence-20261111-v724-ca-state-'+mode)
    row=json.loads((archive/'results.json').read_text(encoding='utf-8'))[-1];a=row['artifact']
    manifest=json.loads((archive/'archive-manifest.json').read_text(encoding='utf-8'))
    assert row['result']=='PASS' and not row['simulated']
    stages.append({'mode':mode,'archive':archive.name,'token':a['token'],'image_sha256':a['sha256'],
        'log_sha256':row['log_sha256'],'return_seconds':row['reset_to_fastboot_seconds'],
        'files':len(manifest['files']),'bytes':sum(r['bytes'] for r in manifest['files'])})
result={'kernel_sha256':actual['kernel_sha256'],'library_sha256':actual['library_sha256'],
        'stages':stages,'actual_production_gli_pixels':384,'actual_bridge_hashes':actual['bridge_state_steps'],
        'final_close':actual['final_close'],'final_caller_close':actual['final_caller_close'],
        'prior_v723_failed_acceptance_preserved':True,'full_panel_fps_audio_wireless_goal_not_complete':True}
(here/'completed-stages.json').write_text(json.dumps(result,indent=2)+'\n',encoding='utf-8')
host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
files=[patch/'GPU-CA-STATE-2026-11-11.md',patch/'CONTINUE-GPU-CA-STATE-2026-11-11.md',here/'completed-stages.json',here/'state-actual-evidence.json',here/'cpu-actual-evidence.json']
subprocess.run(['ssh','-o','BatchMode=yes',host,'mkdir -p '+remote],check=True,timeout=20)
subprocess.run(['scp','-q',*map(str,files),host+':'+remote+'/'],check=True,timeout=40)
code="""from pathlib import Path
import hashlib
root=Path('Desktop/ios-xperia-xz1c');folder=root/'research/lilac-gles-ca-state-runtime-20261111'
for name,digest in EXPECTED.items():assert hashlib.sha256((folder/name).read_bytes()).hexdigest()==digest,name
title='## 2026-11-11 v724 + CA上下文隔离新库实机PASS'
note=root/'NOTES.md';old=note.read_text(encoding='utf-8')
if title not in old:note.write_text(title+chr(10)*2+(folder/'GPU-CA-STATE-2026-11-11.md').read_text(encoding='utf-8')+chr(10)+old,encoding='utf-8')
print('CA_STATE_COMPLETED_MAC_NOTES_SYNCED; no device operations')
""".replace('EXPECTED',repr({p.name:hashlib.sha256(p.read_bytes()).hexdigest() for p in files}))
local=here/'sync_mac_completed.py';local.write_text(code,encoding='utf-8')
subprocess.run(['scp','-q',str(local),host+':'+remote+'/'],check=True,timeout=20)
subprocess.run(['ssh','-o','BatchMode=yes',host,'python3 '+remote+'/sync_mac_completed.py'],check=True,timeout=25)
print(json.dumps({'stages':stages,'full_goal_remains_active':True}),flush=True)
