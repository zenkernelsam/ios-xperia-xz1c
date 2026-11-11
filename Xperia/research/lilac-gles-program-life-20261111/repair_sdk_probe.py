"""Preserve the failed SDK build and fix only the probe's C namespace/zero-handle spelling."""
import hashlib,json,shutil
from pathlib import Path
here=Path(__file__).resolve().parent;saved=here/'sdk-first-failure'
assert not saved.exists();saved.mkdir();shutil.copytree(here/'sources',saved/'sources')
for name in ('build.log','build.rc','build-dispatch.log','final-source-validation.json','source-manifest.json','lifecycle-provenance.json'):
    if (here/name).exists():shutil.copy2(here/name,saved/name)
for name in ('build.rc','build.log','build-dispatch.log'):(here/name).rename(saved/('original-'+name))
p=here/'sources/program_lifecycle_probe.c';s=p.read_text(encoding='utf-8').replace('link(void *c,GLuint program)','probe_link(void *c,GLuint program)').replace('link(c,program)','probe_link(c,program)').replace('sgl_UseProgramObjectARB(c,NULL)','sgl_UseProgramObjectARB(c,(GLhandleARB)0)');p.write_text(s,encoding='utf-8')
p=here/'test_lifecycle.c';s=p.read_text(encoding='utf-8').replace('typedef void *GLhandleARB;typedef void *id;','typedef uintptr_t GLhandleARB;typedef void *id;').replace('sgl_UseProgramObjectARB(&ctx,NULL)','sgl_UseProgramObjectARB(&ctx,(GLhandleARB)0)');p.write_text(s,encoding='utf-8')
m=json.loads((here/'source-manifest.json').read_text(encoding='utf-8'))
m['sources']={p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (here/'sources').rglob('*') if p.is_file()}
(here/'source-manifest.json').write_text(json.dumps(m,indent=2)+'\n',encoding='utf-8')
(saved/'reason.json').write_text(json.dumps({'device_operations':0,'kernel_unchanged':True,'reason':'Probe helper link collided with POSIX link; Mesa macOS GLhandleARB is integer, so null handle must be cast zero','repair':'Only renamed probe helper and used exact-width integer GLhandleARB in host fixture and zero arguments','source_and_failed_build_preserved':True})+'\n',encoding='utf-8')
print('SDK failure sources/logs preserved; probe helper and zero handle repaired')
