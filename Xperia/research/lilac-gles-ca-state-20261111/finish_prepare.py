import hashlib,json,re
from pathlib import Path
here=Path(__file__).resolve().parent
path=here/'sources/eagl.c';source=path.read_text(encoding='utf-8')
names=['rect_shaders','rect_programs','n_rect_shaders','n_rect_programs','tex_w','tex_h','unit_2d','unit_rect','unit_held','copies','tex_argb','prog_units','fbfetch_shaders','n_fbfetch_shaders','fbfetch_sampler','fbfetch_scale','fbfetch_pending']
head,tail=source.split('struct sgl_context {',1)
for n in names:head=re.sub(r'\b'+n+r'\b',n+'_',head)
source=head+'struct sgl_context {'+tail
for n in names:source=source.replace('#define '+n+' (SGL_STATE->'+n+')','#define '+n+' (SGL_STATE->'+n+'_)')
source=source.replace('c->render->copies[','c->render->copies_[')
source=source.replace('sweetgl_bridge_probe_surface(void *opaque, IOSurfaceRef surface)','sweetgl_bridge_probe_surface(void *opaque, IOSurfaceRef surface, unsigned target)')
source=source.replace('bind_surface(surface,GL_TEXTURE_2D,GL_RGBA,GL_UNSIGNED_BYTE,0,"bridge-probe")','bind_surface(surface,target,GL_RGBA,GL_UNSIGNED_BYTE,0,"bridge-probe")')
path.write_text(source,encoding='utf-8')
p=here/'sources/bridge_state_probe.c';s=p.read_text(encoding='utf-8').replace('sweetgl_bridge_probe_surface(void *,IOSurfaceRef);','sweetgl_bridge_probe_surface(void *,IOSurfaceRef,unsigned);').replace('sweetgl_bridge_probe_surface(ctx[i],surface[i])','sweetgl_bridge_probe_surface(ctx[i],surface[i],i?GL_TEXTURE_2D:0x84F5)');p.write_text(s,encoding='utf-8')
sha=lambda p:hashlib.sha256(p.read_bytes()).hexdigest()
sources={p.relative_to(here).as_posix():sha(p) for p in (here/'sources').rglob('*') if p.is_file()}
prior=json.loads((here.parent/'lilac-gles-copy-reuse-20261111/source-manifest.json').read_text(encoding='utf-8'))
changes=[n for n,d in sources.items() if prior['sources'].get(n)!=d]
assert set(changes)=={'sources/eagl.c','sources/sweetgl.c','sources/build.sh','sources/bridge_state_probe.c'},changes
(here/'source-manifest.json').write_text(json.dumps({'sources':sources,'changes':changes,'prior_library_sha256':'c5e1661076af541cbd38d0b2795fcf3e48f06b9c1cf28c4522e68919d6178cdf'},indent=2)+'\n',encoding='utf-8')
print('Candidate state field names and probe target finalized; 4 source changes')
