"""Compile only the CA state RAM candidate. Keep the proven v724 XNU intact."""
import hashlib,json,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent;prior=here.parent/'lilac-gles-program-life-20261111'
host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
ssh=['ssh','-o','BatchMode=yes','-o','ConnectTimeout=8',host]
scp=['scp','-q','-o','BatchMode=yes','-o','ConnectTimeout=8']
sha=lambda p:hashlib.sha256(Path(p).read_bytes()).hexdigest()
def run(args,timeout=45):
    r=subprocess.run(args,capture_output=True,text=True,encoding='utf-8',timeout=timeout)
    assert r.returncode==0,r.stdout+r.stderr
    return r.stdout+r.stderr
assert not (here/'build.rc').exists() and not (here/'ramfs').exists()
m=json.loads((here/'source-manifest.json').read_text(encoding='utf-8'))
for name,digest in m['sources'].items():
    assert sha(here/name)==digest,name
    if name not in m['changes']:assert sha(prior/name)==digest,name
proof=json.loads((here/'lifecycle-provenance.json').read_text(encoding='utf-8'))
assert proof['actual_shader_program_lifecycle_bodies_sanitized'] and proof['actual_prior_same_object_capacity_failure_reproduced']
name_proof=json.loads((here/'name-reuse-provenance.json').read_text(encoding='utf-8'))
assert name_proof['actual_fresh_empty_private_namespace_init_sanitized']
for name,digest in name_proof['sources'].items():assert sha(here/name)==digest,name
for name,digest in proof['sources'].items():assert sha(here/name)==digest,name
for name in ('build-mac.sh','sources/build.sh'):assert b'\r' not in (here/name).read_bytes(),name
validation=json.loads((here/'prior-source-validation.json').read_text(encoding='utf-8'))
validation.update(sources=m['sources'],actual_ca_context_state_and_gl_bind_bodies_sanitized=True,
    actual_shared_resource_cache_locked_bodies_sanitized=True,actual_production_gli_pixels_pending=True,actual_shader_program_lifecycle_bodies_sanitized=True,actual_fresh_private_shader_name_reuse_init_sanitized=True,
    original_full_surface_and_caller_selftest_bodies_unchanged=True,kernel_version=724,
    shared_contexts_supported=False,one_current_thread_per_gl_context_required=True)
(here/'final-source-validation.json').write_text(json.dumps(validation,indent=2)+'\n',encoding='utf-8')
audit=run(ssh+['python3 Desktop/ios-xperia-xz1c/research/lilac-loop-map-boundary-v724/audit_sources.py'])
(here/'kernel-audit-before.log').write_text(audit,encoding='utf-8')
actual=run(ssh+['shasum -a 256 Desktop/ios-xperia-xz1c/dxb/build/xnu.sym/kernel.development.sweet'])
assert actual.split()[0]=='da6ddc44fc074eb393f135e1395798483fe2a52eb420dfecea883e0833136c9a',actual
run(scp+['-r',str(here/'sources'),str(here/'build-mac.sh'),str(here/'make_ram_image.py'),str(here/'combine_ram_remote.py'),host+':'+remote+'/'],60)
print('PROGRAM_LIFECYCLE_RAM_BUILD_STARTED; proven v724 XNU unchanged',flush=True)
r=subprocess.run(ssh+['bash '+remote+'/build-mac.sh'],capture_output=True,text=True,encoding='utf-8',timeout=600)
(here/'build-dispatch.log').write_text(r.stdout+r.stderr,encoding='utf-8')
for name in ('build.log','build.rc'):run(scp+[host+':'+remote+'/'+name,str(here/name)],60)
if r.returncode:
    print((here/'build.log').read_text(encoding='utf-8',errors='replace')[-5500:]);raise SystemExit(r.returncode)
assert (here/'build.rc').read_text().strip()=='0'
(here/'make-ram.log').write_text(run(ssh+['python3 '+remote+'/make_ram_image.py'],180),encoding='utf-8')
run(scp+['-r',host+':'+remote+'/ramfs',str(here)+'/'],60)
run(scp+[host+':'+remote+'/sources/out/sweetgl.dylib',str(here/'sweetgl.normal.dylib')],45)
(here/'combine-ram.log').write_text(run(ssh+['python3 '+remote+'/combine_ram_remote.py'],180),encoding='utf-8')
run(scp+['-r',host+':'+remote+'/ramfs-render',str(here)+'/'],60)
audit=run(ssh+['python3 Desktop/ios-xperia-xz1c/research/lilac-loop-map-boundary-v724/audit_sources.py'])
(here/'kernel-audit-after.log').write_text(audit,encoding='utf-8')
ram=json.loads((here/'ramfs-render/manifest.json').read_text(encoding='utf-8'))
assert ram['readonly_host_verified'] and sha(here/'ramfs/sweetgl.dylib')==ram['library_sha256']
assert b'program life selftest' in (here/'ramfs/sweetgl.dylib').read_bytes()
print(json.dumps({'build_rc':0,'kernel_sha256':actual.split()[0],'library_sha256':ram['library_sha256'],
    'library_bytes':ram['library_bytes'],'raw_image_sha256':ram['raw_image_sha256'],'blob_sha256':ram['blob_sha256'],'device_operations':0}),flush=True)
