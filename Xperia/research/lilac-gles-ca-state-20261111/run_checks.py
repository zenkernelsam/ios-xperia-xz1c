import datetime,hashlib,importlib.util,json,re,subprocess
from pathlib import Path
here=Path(__file__).resolve().parent
spec=importlib.util.spec_from_file_location('reader',here.parent/'lilac-gpu-withdraw-v722/source_contract.py')
reader=importlib.util.module_from_spec(spec);spec.loader.exec_module(reader)
def actual_body(source,name):
    # Match the definition, skipping forward declarations and calls.
    match=re.search(r'\b'+re.escape(name)+r'\([^;{}]*\)\s*\{',source)
    assert match,name
    return reader.body(source[match.start():],name)
source=(here/'sources/eagl.c').read_text(encoding='utf-8')
body=source[source.index('/* GL names belong'):source.index('static uint32_t\nsgl_native_error')]
# sgl_image is irrelevant to these actual GLI state bodies and depends on Mesa.
a=body.index('struct sgl_image {');b=body.index('__thread void *sgl_current;',a);body=body[:a]+body[b:]
for name,ret in [('sgl_bind','void'),('active_unit','static int'),('sgl_tgt','GLenum'),('tex_size_bound','static void'),('copy_forget','static void'),('set_swizzle','static void'),('sgl_BindTexture','void'),('sgl_DeleteTextures','void')]:
    body+=ret+' '+actual_body(source,name)+'\n'
(here/'state-bodies.inc').write_text(body,encoding='utf-8')
(here/'transfer-body.inc').write_text('static uint32_t '+actual_body(source,'copy_transfer')+'\n',encoding='utf-8')
context=(here/'sources/sweetgl.c').read_text(encoding='utf-8');cb=''
for name,ret in [('sweetgl_create','struct sweetgl_ctx *'),('sweetgl_make_current','bool'),('sweetgl_destroy','void'),('sweetgl_current_identity','uint64_t')]:cb+=ret+' '+actual_body(context,name)+'\n'
(here/'context-bodies.inc').write_text(cb,encoding='utf-8')
rb=source[source.index('struct surf_res {'):source.index('static bool\nsurf_res_same')]
for name,ret in [('surf_res_same','static bool'),('surf_res_get','static struct pipe_resource *'),('surf_res_put','static void')]:rb+=ret+' '+actual_body(source,name)+'\n'
(here/'resource-bodies.inc').write_text(rb,encoding='utf-8')
prior=(here/'before/eagl.c').read_text(encoding='utf-8')
for fn in ('copy_transfer','copy_surface_upload','bind_surface_storage','sweetgl_probe_import_texture','sweetgl_copy_probe_update'):
    assert actual_body(source,fn)==actual_body(prior,fn),fn
for file,fn in [('sweetgl.c','sweetgl_selftest'),('surface_probe.c','sweetgl_surface_selftest'),('caller_probe.c','sweetgl_caller_selftest'),('copy_refresh_probe.c','sweetgl_copy_refresh_selftest'),('copy_context_probe.c','sweetgl_copy_context_selftest')]:
    assert actual_body((here/'sources'/file).read_text(encoding='utf-8'),fn)==actual_body((here/'before'/file).read_text(encoding='utf-8'),fn),fn
host='ciscohe@192.168.68.54';remote='Desktop/ios-xperia-xz1c/research/'+here.name
ssh=['ssh','-o','BatchMode=yes','-o','ConnectTimeout=8',host]
subprocess.run(ssh+['mkdir -p '+remote],check=True,timeout=20)
subprocess.run(['scp','-q','-r',str(here/'sources'),host+':'+remote+'/'],check=True,timeout=40)
files=[here/('test_'+n+'.c') for n in ('copy_core','transfer','context','state','resource_cache')]+[here/(n+'-bodies.inc') for n in ('state','context','resource')]+[here/'transfer-body.inc']
subprocess.run(['scp','-q',*map(str,files),host+':'+remote+'/'],check=True,timeout=25)
attempt=here/'checks'/datetime.datetime.now().strftime('%Y%m%d-%H%M%S');attempt.mkdir(parents=True)
for name in ('copy_core','transfer','context','state','resource_cache'):
    r=subprocess.run(ssh+['cd '+remote+' && clang -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined test_'+name+'.c -o test-'+name+' && ./test-'+name],capture_output=True,text=True,encoding='utf-8',timeout=40)
    (attempt/(name+'.log')).write_text(r.stdout+r.stderr,encoding='utf-8');(attempt/(name+'.rc')).write_text(str(r.returncode)+'\n')
    print(r.stdout+r.stderr,flush=True);assert r.returncode==0,name
proof={'actual_stable_copy_core_and_gl_transfer_sanitized':True,'actual_ca_context_state_and_gl_bind_bodies_sanitized':True,
       'actual_context_make_current_failure_preserves_prior':True,'original_full_surface_and_caller_selftest_bodies_unchanged':True,
       'actual_production_gli_pixels_pending':True,'actual_shared_resource_cache_locked_bodies_sanitized':True,'device_operations':0,'attempt':str(attempt),
       'sources':{p.relative_to(here).as_posix():hashlib.sha256(p.read_bytes()).hexdigest() for p in files+list((here/'sources').rglob('*.h'))+[here/'sources/eagl.c',here/'sources/sweetgl.c',here/'sources/bridge_state_probe.c']}}
(here/'state-provenance.json').write_text(json.dumps(proof,indent=2)+'\n',encoding='utf-8')
