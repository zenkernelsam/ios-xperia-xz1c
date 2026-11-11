"""Publish only this task's source/docs on a new branch, preserving the shared checkout/index."""
import hashlib,json,os,subprocess,tempfile
from pathlib import Path
here=Path(__file__).resolve().parent;patch=here.parent.parent
def run(args,env=None,data=None,timeout=45):
    result=subprocess.run(args,cwd=patch,env=env,input=data,capture_output=True,timeout=timeout)
    assert result.returncode==0,result.stdout.decode('utf-8','replace')+result.stderr.decode('utf-8','replace')
    return result.stdout.decode('utf-8','replace').strip()
repo=Path(run(['git','rev-parse','--show-toplevel'])).resolve()
base=run(['git','rev-parse','origin/main']);head=run(['git','rev-parse','HEAD'])
index_before=run(['git','diff','--cached','--raw'])
branch='refs/heads/codex/xperia-v724-gles-lifecycle-20261111'
exists=subprocess.run(['git','show-ref','--verify','--quiet',branch],cwd=patch)
assert exists.returncode==1,'Never overwrite an existing branch'
temp=Path(tempfile.mkdtemp(prefix='lilac-source-git-',dir=os.environ['TEMP']))
env=os.environ.copy();env.update(GIT_INDEX_FILE=str(temp/'index'),GIT_TERMINAL_PROMPT='0',GCM_INTERACTIVE='Never')
run(['git','read-tree',base],env)
files=[patch/name for name in ('AGENTS.md','GPU-STORAGE-BOUNDARY-2026-11-11.md','CONTINUE-GPU-BOUNDARY-2026-11-11.md',
       'GPU-CA-STATE-2026-11-11.md','CONTINUE-GPU-CA-STATE-2026-11-11.md',
       'GPU-PROGRAM-LIFECYCLE-2026-11-11.md','CONTINUE-GPU-PROGRAM-LIFE-2026-11-11.md')]
folders=['lilac-gles-ca-state-20261111','lilac-gles-ca-state-runtime-20261111',
         'lilac-gles-program-life-20261111','lilac-gles-program-life-runtime-20261111',
         'lilac-gles-program-name-reuse-20261111','lilac-gles-program-name-runtime-20261111']
allowed={'.py','.c','.h','.inc','.sh','.md','.json','.txt','.patch'}
for name in folders:
    folder=patch/'research'/name
    files.extend(p for p in folder.iterdir() if p.is_file() and p.suffix in allowed)
    for sub in ('sources','before'):
        if (folder/sub).exists():files.extend(p for p in (folder/sub).rglob('*') if p.is_file() and p.suffix in allowed and 'out' not in p.relative_to(folder/sub).parts)
files=sorted(set(files),key=lambda p:str(p))
assert all(p.resolve().is_relative_to(patch.resolve()) for p in files)
rows=[]
for path in files:
    raw=path.read_bytes();assert len(raw)<4<<20,path
    rel=path.resolve().relative_to(repo).as_posix()
    blob=run(['git','hash-object','--no-filters','-w','--',str(path)],env)
    stored=subprocess.run(['git','cat-file','blob',blob],cwd=patch,capture_output=True,check=True).stdout
    assert stored==raw,path
    mode='100755' if path.suffix=='.sh' else '100644'
    run(['git','update-index','--add','--cacheinfo',mode,blob,rel],env)
    rows.append({'path':rel,'sha256':hashlib.sha256(raw).hexdigest(),'bytes':len(raw)})
tree=run(['git','write-tree'],env)
message=('Xperia: isolate CA state and recycle shader/program metadata\n\n'
         'Repeated shader source/relink updates replace existing records; compiled hints and pending source stay separate. '
         'Fresh private Mesa contexts reclaim GL names, with deferred deletion and sampler mask refresh preserved.\n\n'
         'Real FD540 tests cover full-frame/caller coherence, 160 relinks, 320 draws and exact name reuse. '
         'Five one-shot trials returned through PON06; the first REVISE and incomplete panel UI are explicitly preserved.\n'
         'This branch contains source, verifier metadata and handoff documents. Device images, raw logs, camera frames and backups stay local.\n')
commit=run(['git','commit-tree',tree,'-p',base],env,message.encode('utf-8'))
run(['git','update-ref',branch,commit,'0'*40],env)
assert run(['git','rev-parse','HEAD'])==head and run(['git','diff','--cached','--raw'])==index_before
proof={'branch':branch,'commit':commit,'parent':base,'shared_head_preserved':head,'shared_index_preserved':True,
       'files':rows,'source_bytes':sum(r['bytes'] for r in rows),'binary_images_logs_camera_and_backups_excluded':True}
(here/'source-snapshot.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
print(json.dumps({k:proof[k] for k in ('branch','commit','parent','shared_index_preserved','source_bytes')},indent=2),flush=True)
result=subprocess.run(['git','push','origin',branch+':'+branch],cwd=patch,env=env,capture_output=True,timeout=120)
(here/'source-push.log').write_bytes(result.stdout+result.stderr)
assert result.returncode==0,(result.stdout+result.stderr).decode('utf-8','replace')
proof['pushed']=True;(here/'source-snapshot.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
print('SOURCE_BRANCH_PUSHED; shared checkout/index and unrelated unpublished commit preserved',flush=True)
