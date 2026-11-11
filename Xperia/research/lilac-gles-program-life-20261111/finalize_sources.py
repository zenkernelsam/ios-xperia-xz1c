import hashlib,json
from pathlib import Path
here=Path(__file__).resolve().parent
p=here/'sources/eagl.h';s=p.read_text(encoding='utf-8')
assert s.count('#endif')==1
s=s.replace('#endif\n','').rstrip()+'\n\n#endif\n';p.write_text(s,encoding='utf-8')
prior=json.loads((here.parent/'lilac-gles-ca-state-20261111/source-manifest.json').read_text(encoding='utf-8'))
sources={p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (here/'sources').rglob('*') if p.is_file()}
changes=[n for n,d in sources.items() if prior['sources'].get(n)!=d]
assert set(changes)=={'sources/eagl.c','sources/eagl.h','sources/gen-dispatch.py','sources/sweetgl.c','sources/build.sh','sources/program_lifecycle_probe.c'},changes
(here/'source-manifest.json').write_text(json.dumps({'sources':sources,'changes':changes,'prior_library_sha256':'e512a5bca253fc44848e42d39079c462fe8a658521e0db0db3a53c0232a8a9d8'},indent=2)+'\n',encoding='utf-8')
print('6 RAM source changes bound; v724 Kernel untouched')
