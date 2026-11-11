"""Preserve the first compiled candidate; bind new spatial readback hashes to the rebuild."""
import hashlib,json
from pathlib import Path
here=Path(__file__).resolve().parent
saved=here/'first-build-uniform-pattern';assert not saved.exists();saved.mkdir()
for name in ('build.rc','build.log','build-dispatch.log','make-ram.log','combine-ram.log','kernel-audit-before.log','kernel-audit-after.log','final-source-validation.json','source-manifest.json','state-provenance.json','sweetgl.normal.dylib','ramfs','ramfs-render'):
    src=here/name;assert src.exists(),name;src.rename(saved/name)
m=json.loads((saved/'source-manifest.json').read_text(encoding='utf-8'))
m['sources']={p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (here/'sources').rglob('*') if p.is_file()}
(here/'source-manifest.json').write_text(json.dumps(m,indent=2)+'\n',encoding='utf-8')
(saved/'reason.json').write_text(json.dumps({'first_library_sha256':'d3b3fc5a72cf38297ad7f428742cd19dbb8d0c5d6af39241edc1f636ef165ad3','not_deployed':True,'reason':'Strengthened new GLI acceptance to independent spatial pixel hashes, different layouts, rectangle program and ARGB swizzle','device_operations':0})+'\n',encoding='utf-8')
print('First candidate preserved; spatial bridge probe rebuild required')
