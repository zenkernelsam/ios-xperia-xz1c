import datetime,hashlib,importlib.util,json,re,subprocess,sys
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('reader',here.parent/'lilac-gpu-withdraw-v722/source_contract.py')
reader=importlib.util.module_from_spec(spec);spec.loader.exec_module(reader)
def actual_body(source,name):
    match=re.search(r'\b'+re.escape(name)+r'\([^;{}]*\)\s*\{',source);assert match,name
    return reader.body(source[match.start():],name)
source=(here/'sources/eagl.c').read_text(encoding='utf-8')
def prefix(src):
    out=src[src.index('/* GL names belong'):src.index('static uint32_t\nsgl_native_error')]
    a=out.index('struct sgl_image {');b=out.index('__thread void *sgl_current;',a);return out[:a]+out[b:]
body=prefix(source)
for name,ret in [('sgl_bind','void'),('active_unit','static int'),('sgl_tgt','GLenum'),('tex_size_bound','static void'),('copy_forget','static void'),('set_swizzle','static void'),('sgl_BindTexture','void'),('sgl_DeleteTextures','void')]:body+=ret+' '+actual_body(source,name)+'\n'
(here/'state-bodies.inc').write_text(body,encoding='utf-8')
(here/'transfer-body.inc').write_text('static uint32_t '+actual_body(source,'copy_transfer')+'\n',encoding='utf-8')
context=(here/'sources/sweetgl.c').read_text(encoding='utf-8');cb=''
for name,ret in [('sweetgl_create','struct sweetgl_ctx *'),('sweetgl_make_current','bool'),('sweetgl_destroy','void'),('sweetgl_current_identity','uint64_t')]:cb+=ret+' '+actual_body(context,name)+'\n'
(here/'context-bodies.inc').write_text(cb,encoding='utf-8')
rb=source[source.index('struct surf_res {'):source.index('static bool\nsurf_res_same')]
for name,ret in [('surf_res_same','static bool'),('surf_res_get','static struct pipe_resource *'),('surf_res_put','static void')]:rb+=ret+' '+actual_body(source,name)+'\n'
(here/'resource-bodies.inc').write_text(rb,encoding='utf-8')
common=[('sgl_bind','void'),('sgl_native_error','static uint32_t'),('sgl_visible_error','static GLenum'),('sgl_surface_begin','static bool'),('sgl_surface_error','static GLenum'),('sgl_surface_end','static GLenum')]
lifecycle=[('shader_forget','static void'),('shader_reap','static void'),('shader_stage','static bool'),('shader_compiled','static void'),('program_forget','static void'),('program_reap','static void'),('sgl_CreateShaderObjectARB','GLhandleARB'),('sgl_CreateProgramObjectARB','GLhandleARB'),('sgl_UseProgramObjectARB','void'),('sgl_Uniform1i','void'),('sgl_Uniform1iv','void')]
functions=[('sgl_DeleteObjectARB','void'),('sgl_ShaderSourceARB','void'),('rect_link','static void'),('fbfetch_link','static void'),('sgl_CompileShaderARB','void'),('sgl_LinkProgramARB','void')]
for old in (False,True):
    src=(here.parent/'lilac-gles-ca-state-20261111/sources/eagl.c').read_text(encoding='utf-8') if old else source
    code=prefix(src)
    code+=src[src.index('static const char rect_prelude[]'):src.index('void\nsgl_ShaderSourceARB')]
    code+='#define H(o) ((GLuint)(uintptr_t)(o))\n'
    for name,ret in common+(lifecycle if not old else [])+functions:code+=ret+' '+actual_body(src,name)+'\n'
    (here/('old-lifecycle-bodies.inc' if old else 'lifecycle-bodies.inc')).write_text(code,encoding='utf-8')
prior=(here/'before/eagl.c').read_text(encoding='utf-8')
for fn in ('copy_transfer','copy_surface_upload','bind_surface_storage','sweetgl_probe_import_texture','sweetgl_copy_probe_update','draw_prep','feedback_barrier','fbfetch_bind'):
    assert actual_body(source,fn)==actual_body(prior,fn),fn
for file,fn in [('sweetgl.c','sweetgl_selftest'),('surface_probe.c','sweetgl_surface_selftest'),('caller_probe.c','sweetgl_caller_selftest'),('copy_refresh_probe.c','sweetgl_copy_refresh_selftest'),('copy_context_probe.c','sweetgl_copy_context_selftest'),('bridge_state_probe.c','sweetgl_bridge_state_selftest')]:
    assert actual_body((here/'sources'/file).read_text(encoding='utf-8'),fn)==actual_body((here/'before'/file).read_text(encoding='utf-8'),fn),fn
host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
ssh=['ssh','-o','BatchMode=yes','-o','ConnectTimeout=8',host]
subprocess.run(ssh+['mkdir -p '+remote],check=True,timeout=20)
subprocess.run(['scp','-q','-r',str(here/'sources'),host+':'+remote+'/'],check=True,timeout=40)
files=[p for p in here.iterdir() if p.is_file() and (p.name.startswith('test_') or p.suffix=='.inc')]
subprocess.run(['scp','-q',*map(str,files),host+':'+remote+'/'],check=True,timeout=25)
attempt=here/'checks'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S');attempt.mkdir(parents=True)
all_modes=[('copy_core',''),('transfer',''),('context',''),('state',''),('resource_cache',''),('lifecycle',''),('lifecycle-old','-DOLD_LIFECYCLE -Wno-unused-function -Wno-unused-variable')]
only=sys.argv[1:]==['--lifecycle-only']
prior_proof=json.loads((here/'lifecycle-provenance.json').read_text(encoding='utf-8')) if only else None
if only:
    for name,digest in prior_proof['sources'].items():
        if name!='test_lifecycle.c':assert hashlib.sha256((here/name).read_bytes()).hexdigest()==digest,name
for name,flags in (all_modes[-2:] if only else all_modes):
    file='lifecycle' if name=='lifecycle-old' else name
    r=subprocess.run(ssh+['cd '+remote+' && clang -std=c11 -Wall -Wextra -Werror -Wno-unused-function '+flags+' -fsanitize=address,undefined test_'+file+'.c -o test-'+name+' && ./test-'+name],capture_output=True,text=True,encoding='utf-8',timeout=40)
    (attempt/(name+'.log')).write_text(r.stdout+r.stderr,encoding='utf-8');(attempt/(name+'.rc')).write_text(str(r.returncode)+'\n')
    print(r.stdout+r.stderr,flush=True);assert r.returncode==0,name
proof={'actual_stable_copy_core_and_gl_transfer_sanitized':True,'actual_ca_context_state_and_gl_bind_bodies_sanitized':True,
       'actual_shared_resource_cache_locked_bodies_sanitized':True,'actual_shader_program_lifecycle_bodies_sanitized':True,
       'actual_prior_same_object_capacity_failure_reproduced':True,'actual_failed_link_preserves_previous_program_cache':True,
       'actual_deferred_shader_and_program_delete_reuse_verified':True,'actual_production_gli_lifecycle_pixels_pending':True,
       'device_operations':0,'attempt':str(attempt),'unchanged_base_tests_from':prior_proof['attempt'] if only else None,'sources':{p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files+list((here/'sources').rglob('*.h'))+[here/'sources/eagl.c',here/'sources/eagl.h',here/'sources/gen-dispatch.py']}}
(here/'lifecycle-provenance.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
