"""Resume packing the successful spatial build, preserving the prior remote image directories."""
import hashlib,json,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent;host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
ssh=['ssh','-o','BatchMode=yes',host];scp=['scp','-q']
def run(args,timeout=45):
    r=subprocess.run(args,capture_output=True,text=True,encoding='utf-8',timeout=timeout)
    assert r.returncode==0,r.stdout+r.stderr
    return r.stdout+r.stderr
assert (here/'build.rc').read_text().strip()=='0' and not (here/'ramfs').exists()
(here/'packing-first-failure.json').write_text(json.dumps({'build_rc':0,'reason':'Old remote RAM image candidates deliberately rejected overwrite by make_ram_image.py','device_operations':0,'recovery':'Move verified unmounted prior RAM directories inside same candidate folder, then pack without recompiling'})+'\n',encoding='utf-8')
code="""import subprocess
from pathlib import Path
here=Path('Desktop/ios-xperia-xz1c/research/lilac-gles-ca-state-20261111').resolve()
info=subprocess.run(['hdiutil','info'],capture_output=True,text=True,check=True).stdout
assert str(here) not in info, 'Do not move mounted RAM image or mount directory'
saved=here/'first-build-uniform-pattern';saved.mkdir(exist_ok=True)
for name in ('ramfs','ramfs-render','mount','mount-render'):
    src=here/name;dst=saved/name
    if src.exists():
        assert src.resolve().parent==here and dst.resolve().parent==saved and not dst.exists()
        src.rename(dst)
print('PREVIOUS_REMOTE_RAM_CANDIDATES_PRESERVED')
"""
(here/'preserve_remote_ram.py').write_text(code,encoding='utf-8')
run(scp+[str(here/'preserve_remote_ram.py'),host+':'+remote+'/'])
print(run(ssh+['python3 '+remote+'/preserve_remote_ram.py']),flush=True)
(here/'make-ram.log').write_text(run(ssh+['python3 '+remote+'/make_ram_image.py'],180),encoding='utf-8')
run(scp+['-r',host+':'+remote+'/ramfs',str(here)+'/'],60)
run(scp+[host+':'+remote+'/sources/out/sweetgl.dylib',str(here/'sweetgl.normal.dylib')])
(here/'combine-ram.log').write_text(run(ssh+['python3 '+remote+'/combine_ram_remote.py'],180),encoding='utf-8')
run(scp+['-r',host+':'+remote+'/ramfs-render',str(here)+'/'],60)
(here/'kernel-audit-after.log').write_text(run(ssh+['python3 Desktop/ios-xperia-xz1c/research/lilac-loop-map-boundary-v724/audit_sources.py']),encoding='utf-8')
m=json.loads((here/'ramfs-render/manifest.json').read_text(encoding='utf-8'))
assert m['readonly_host_verified'] and m['library_sha256']==hashlib.sha256((here/'ramfs/sweetgl.dylib').read_bytes()).hexdigest()
print(json.dumps({'build_rc':0,'library_sha256':m['library_sha256'],'library_bytes':m['library_bytes'],'raw_image_sha256':m['raw_image_sha256'],'blob_sha256':m['blob_sha256'],'device_operations':0}),flush=True)
