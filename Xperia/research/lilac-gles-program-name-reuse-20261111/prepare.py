"""Keep the failed deployed candidate and enable Mesa's existing private-namespace ID reuse."""
import hashlib,json,shutil
from pathlib import Path
here=Path(__file__).resolve().parent;prior=here.parent/'lilac-gles-program-life-20261111'
assert not (here/'sources').exists()
old=json.loads((prior/'source-manifest.json').read_text(encoding='utf-8'))
for name,digest in old['sources'].items():assert hashlib.sha256((prior/name).read_bytes()).hexdigest()==digest,name
for dst in ('sources','before'):shutil.copytree(prior/'sources',here/dst,ignore=shutil.ignore_patterns('out'))
for name in ('build-mac.sh','make_ram_image.py','combine_ram_remote.py','test_copy_core.c','test_transfer.c','test_context.c','test_state.c','test_resource_cache.c','test_lifecycle.c','run_checks.py'):
    shutil.copy2(prior/name,here/name)
shutil.copy2(prior/'final-source-validation.json',here/'prior-source-validation.json')
p=here/'sources/sweetgl.c';s=p.read_text(encoding='utf-8')
s=s.replace('#include "sweetgl.h"','#include "sweetgl.h"\n#include "main/hash.h"')
helper='''/* Called only before a new private context is published to its caller. */
static bool sweetgl_prepare_shader_names(struct st_context *st,bool fresh)
{
    if(!fresh || !st || !st->ctx || !st->ctx->Shared)return false;
    struct _mesa_HashTable *names=&st->ctx->Shared->ShaderObjects;
    _mesa_HashLockMutex(names);
    bool empty=names->MaxKey==0;
    _mesa_HashUnlockMutex(names);
    /* EnableNameReuse owns this same mutex; never call it while holding the lock. */
    if(empty)_mesa_HashEnableNameReuse(names);
    return empty && names->alloc_via_idalloc;
}

'''
assert s.count('struct sweetgl_ctx *\nsweetgl_create')==1
s=s.replace('struct sweetgl_ctx *\nsweetgl_create',helper+'struct sweetgl_ctx *\nsweetgl_create')
s=s.replace('\tstruct sweetgl_ctx *c = calloc(1, sizeof(*c));','\tbool reuse=sweetgl_prepare_shader_names(st,share==NULL);\n\tstruct sweetgl_ctx *c = calloc(1, sizeof(*c));')
s=s.replace('\tst->frontend_context = c;\n\treturn c;','\tst->frontend_context = c;\n\tsweet_drm_log("sweetgl: shader names context=%llu fresh=%u reuse=%u",(unsigned long long)c->identity,share==NULL,reuse);\n\treturn c;')
p.write_text(s,encoding='utf-8')
p=here/'sources/program_lifecycle_probe.c';s=p.read_text(encoding='utf-8')
s=s.replace('sgl_UseProgramObjectARB(c,(GLhandleARB)0);if(glIsProgram(program)||glIsShader(fs))goto done;',
    'sgl_UseProgramObjectARB(c,(GLhandleARB)0);\n    bool program_alive=glIsProgram(program),shader_alive=glIsShader(fs);\n    sweet_drm_log("sweetgl: program life retired shader=%u program=%u shader_alive=%u program_alive=%u",fs,program,shader_alive,program_alive);\n    if(program_alive||shader_alive)goto done;')
s=s.replace('bool reused=fs==oldshader&&program==oldprogram;','bool reused=fs==oldshader&&program==oldprogram;\n    sweet_drm_log("sweetgl: program life new_names old_shader=%u old_program=%u shader=%u program=%u same_names=%u",oldshader,oldprogram,fs,program,reused);')
p.write_text(s,encoding='utf-8')
p=here/'test_context.c';s=p.read_text(encoding='utf-8').replace('#include "context-bodies.inc"','static bool sweetgl_prepare_shader_names(struct st_context *st,bool fresh){assert(st);return fresh;}\n#include "context-bodies.inc"');p.write_text(s,encoding='utf-8')
text=(prior/'build_pipeline.py').read_text(encoding='utf-8').replace("prior=here.parent/'lilac-gles-ca-state-20261111'","prior=here.parent/'lilac-gles-program-life-20261111'")
text=text.replace("assert proof['actual_shader_program_lifecycle_bodies_sanitized'] and proof['actual_prior_same_object_capacity_failure_reproduced']", "assert proof['actual_shader_program_lifecycle_bodies_sanitized'] and proof['actual_prior_same_object_capacity_failure_reproduced']\nname_proof=json.loads((here/'name-reuse-provenance.json').read_text(encoding='utf-8'))\nassert name_proof['actual_fresh_empty_private_namespace_init_sanitized']\nfor name,digest in name_proof['sources'].items():assert sha(here/name)==digest,name")
text=text.replace('actual_shader_program_lifecycle_bodies_sanitized=True,','actual_shader_program_lifecycle_bodies_sanitized=True,actual_fresh_private_shader_name_reuse_init_sanitized=True,')
(here/'build_pipeline.py').write_text(text,encoding='utf-8')
sources={p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in (here/'sources').rglob('*') if p.is_file()}
changes=[n for n,d in sources.items() if old['sources'].get(n)!=d]
assert set(changes)=={'sources/sweetgl.c','sources/program_lifecycle_probe.c'},changes
(here/'source-manifest.json').write_text(json.dumps({'sources':sources,'changes':changes,'prior_library_sha256':'6c13acccd00ee248d1ce2bda47107aaec836ee62f41684749cc4f0a011985005'},indent=2)+'\n',encoding='utf-8')
runtime=here.parent/'lilac-gles-program-name-runtime-20261111';runtime.mkdir(exist_ok=True)
old_runtime=here.parent/'lilac-gles-program-life-runtime-20261111'
for name in ('package.py','run_live.py','surface_evidence.py','withdraw_evidence.py','caller_evidence.py','refresh_evidence.py','reuse_evidence.py','boundary_evidence.py','state_evidence.py','lifecycle_evidence.py','archive_run.py','check_policy.py'):
    out=runtime/name;assert not out.exists();out.write_bytes((old_runtime/name).read_bytes())
p=runtime/'package.py';s=p.read_text(encoding='utf-8').replace('lilac-gles-program-life-20261111','lilac-gles-program-name-reuse-20261111')
s=s.replace('    assert s["actual_shader_program_lifecycle_bodies_sanitized"]', '    assert s["actual_fresh_private_shader_name_reuse_init_sanitized"]\n    assert s["actual_shader_program_lifecycle_bodies_sanitized"]')
p.write_text(s,encoding='utf-8')
p=runtime/'archive_run.py';s=p.read_text(encoding='utf-8').replace('evidence-20261111-v724-program-life-','evidence-20261111-v724-program-name-');p.write_text(s,encoding='utf-8')
print('Separate private-name-reuse candidate prepared; previous deployed REVISE retained')
