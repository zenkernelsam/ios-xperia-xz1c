"""Create a separate RAM-library candidate from the byte-audited successful library."""
import hashlib,json,shutil
from pathlib import Path
here=Path(__file__).resolve().parent
prior=here.parent/'lilac-gles-copy-reuse-20261111'
assert not (here/'sources').exists()
manifest=json.loads((prior/'source-manifest.json').read_text(encoding='utf-8'))
for name,digest in manifest['sources'].items():
    assert hashlib.sha256((prior/name).read_bytes()).hexdigest()==digest,name
shutil.copytree(prior/'sources',here/'sources',ignore=shutil.ignore_patterns('out'))
shutil.copytree(prior/'sources',here/'before',ignore=shutil.ignore_patterns('out'))
for name in ('build-mac.sh','make_ram_image.py','combine_ram_remote.py','test_copy_core.c','test_transfer.c','test_context.c'):
    shutil.copy2(prior/name,here/name)
shutil.copy2(prior/'final-source-validation.json',here/'prior-source-validation.json')
source=(here/'sources/eagl.c').read_text(encoding='utf-8')
def replace(a,b):
    global source
    assert source.count(a)==1,a
    source=source.replace(a,b)
state='''/* GL names belong to this non-sharing EAGL/Mesa context, never the process. */
#define RECT_MAX 64
#define TEXSZ_MAX 8192
#define UNITS 16
#define PROG_MAX 4096
#define FBFETCH_MAX 512
struct copied {
    IOSurfaceRef surface;
    struct scu_cache cache;
    GLenum format, type;
};
struct sgl_render_state {
    struct { GLuint shader; char sampler[32]; } rect_shaders[RECT_MAX];
    struct { GLuint program; GLint scale, sampler; } rect_programs[RECT_MAX];
    int n_rect_shaders, n_rect_programs;
    uint16_t tex_w[TEXSZ_MAX], tex_h[TEXSZ_MAX];
    GLuint unit_2d[UNITS], unit_rect[UNITS], unit_held[UNITS];
    struct copied copies[TEXSZ_MAX];
    uint8_t tex_argb[TEXSZ_MAX];
    uint16_t prog_units[PROG_MAX];
    GLuint fbfetch_shaders[FBFETCH_MAX];
    int n_fbfetch_shaders;
    GLint fbfetch_sampler[PROG_MAX], fbfetch_scale[PROG_MAX];
    bool fbfetch_pending;
};
static struct sgl_render_state *sgl_state_create(void)
{
    return calloc(1, sizeof(struct sgl_render_state));
}
static void sgl_state_dispose(struct sgl_render_state *state)
{
    if (!state) return;
    for (unsigned i=0; i<TEXSZ_MAX; ++i)
        if (state->copies[i].surface) CFRelease(state->copies[i].surface);
    free(state);
}

'''
replace('struct sgl_context {',state+'struct sgl_context {')
replace('\tstruct sgl_error_state errors;','\tstruct sgl_error_state errors;\n\tstruct sgl_render_state *render;')
names=['rect_shaders','rect_programs','n_rect_shaders','n_rect_programs','tex_w','tex_h','unit_2d','unit_rect','unit_held','copies','tex_argb','prog_units','fbfetch_shaders','n_fbfetch_shaders','fbfetch_sampler','fbfetch_scale','fbfetch_pending']
macros='\n/* Valid GLI callers have a context-owned state; diagnostic error scopes never use these. */\n'
macros+='#define SGL_STATE (((struct sgl_context *)sgl_current)->render)\n'
macros+=''.join('#define '+n+' (SGL_STATE->'+n+')\n' for n in names)
replace('__thread void *sgl_current;', '__thread void *sgl_current;'+macros)
declarations=[
 '#define RECT_MAX 64\nstatic struct { GLuint shader; char sampler[32]; } rect_shaders[RECT_MAX];\nstatic struct { GLuint program; GLint scale, sampler; } rect_programs[RECT_MAX];\nstatic int n_rect_shaders, n_rect_programs;',
 '#define TEXSZ_MAX 8192\nstatic uint16_t tex_w[TEXSZ_MAX], tex_h[TEXSZ_MAX];',
 '#define UNITS 16\nstatic GLuint unit_2d[UNITS], unit_rect[UNITS], unit_held[UNITS];',
 'struct copied {\n\tIOSurfaceRef surface;\n\tstruct scu_cache cache;\n\tGLenum format, type;\n};\nstatic struct copied copies[TEXSZ_MAX];',
 'static uint8_t tex_argb[TEXSZ_MAX];',
 '#define PROG_MAX 4096\nstatic uint16_t prog_units[PROG_MAX];   /* bit u: a sampler reads unit u; bit 15: known */',
 '#define FBFETCH_MAX 512\nstatic GLuint fbfetch_shaders[FBFETCH_MAX];\nstatic int n_fbfetch_shaders;',
 'static GLint fbfetch_sampler[PROG_MAX], fbfetch_scale[PROG_MAX];\nstatic bool fbfetch_pending;    /* trace the region after this draw */']
for d in declarations:replace(d,'/* Stored in sgl_context.render. */')
replace('\tsweetgl_make_current(c ? c->ctx : NULL);\n\tsgl_current = c;',
        '\tif (sweetgl_make_current(c ? c->ctx : NULL))\n\t\tsgl_current = c;')
replace('\tint slot = -1;\n\tpthread_mutex_lock(&ctx_lock);',
        '\tif (c) { c->render = sgl_state_create(); if (!c->render) { free(c); c = NULL; } }\n\tint slot = -1;\n\tpthread_mutex_lock(&ctx_lock);')
replace('\t\tfree(c);\n\t\tsweetgl_destroy(ctx);','\t\tif (c) sgl_state_dispose(c->render);\n\t\tfree(c);\n\t\tsweetgl_destroy(ctx);')
replace('\tsweetgl_destroy(c->ctx);\n\tfree(c);','\tsweetgl_destroy(c->ctx);\n\tsgl_state_dispose(c->render);\n\tfree(c);')
replace('\t\tsgl_bind(c);\n\t\tcurrent_eagl = eagl;', '\t\tsgl_bind(c);\n\t\tif (sgl_current != c) return NO;\n\t\tcurrent_eagl = eagl;')
replace('static uint64_t surf_res_clock;','static uint64_t surf_res_clock;\nstatic pthread_mutex_t surf_res_lock = PTHREAD_MUTEX_INITIALIZER;')
replace('surf_res_get(const struct surf_res *key)\n{','surf_res_get(const struct surf_res *key)\n{\n\tpthread_mutex_lock(&surf_res_lock);')
replace('\t\t\tpipe_resource_reference(&res, surf_res[i].res);\n\t\t\treturn res;',
        '\t\t\tpipe_resource_reference(&res, surf_res[i].res);\n\t\t\tpthread_mutex_unlock(&surf_res_lock);\n\t\t\treturn res;')
replace('\treturn NULL;\n}\n\nstatic void\nsurf_res_put', '\tpthread_mutex_unlock(&surf_res_lock);\n\treturn NULL;\n}\n\nstatic void\nsurf_res_put')
replace('\tint victim = 0;\n\tfor (int i = 1; i < SURF_RES_MAX; i++) {', '\tpthread_mutex_lock(&surf_res_lock);\n\tint victim = 0;\n\tfor (int i = 1; i < SURF_RES_MAX; i++) {')
replace('\tpipe_resource_reference(&surf_res[victim].res, res);\n}', '\tpipe_resource_reference(&surf_res[victim].res, res);\n\tpthread_mutex_unlock(&surf_res_lock);\n}')
source+='''
/* The acceptance probe uses the production state allocator and GLI wrappers. */
void *sweetgl_bridge_probe_create(void)
{
    struct sweetgl_ctx *ctx=sweetgl_create(2,NULL);
    struct sgl_context *c=ctx ? calloc(1,sizeof(*c)) : NULL;
    if (c) c->render=sgl_state_create();
    if (!c || !c->render) { free(c); sweetgl_destroy(ctx); return NULL; }
    c->ctx=ctx; c->rctx=c; c->api=2; return c;
}
void sweetgl_bridge_probe_destroy(void *opaque)
{
    struct sgl_context *c=opaque;
    if (!c) return;
    if (sgl_current==c) sgl_bind(NULL);
    sweetgl_destroy(c->ctx); sgl_state_dispose(c->render); free(c);
}
bool sweetgl_bridge_probe_surface(void *opaque, IOSurfaceRef surface)
{
    sgl_bind(opaque);
    return sgl_current==opaque && bind_surface(surface,GL_TEXTURE_2D,GL_RGBA,GL_UNSIGNED_BYTE,0,"bridge-probe");
}
void sweetgl_bridge_probe_counts(void *opaque, unsigned tex, unsigned *images, unsigned *updates)
{
    struct sgl_context *c=opaque;
    *images=*updates=0;
    if (c && tex<TEXSZ_MAX) { *images=c->render->copies[tex].cache.images; *updates=c->render->copies[tex].cache.subimages; }
}
'''
(here/'sources/eagl.c').write_text(source,encoding='utf-8')
gl=(here/'sources/sweetgl.c').read_text(encoding='utf-8')
gl=gl.replace('bool sweetgl_copy_context_selftest(void);','bool sweetgl_copy_context_selftest(void);\nbool sweetgl_bridge_state_selftest(void);')
assert gl.count('sweetgl_copy_context_selftest();')==1
gl=gl.replace('sweetgl_copy_context_selftest();','{ if (sweetgl_copy_context_selftest()) sweetgl_bridge_state_selftest(); }')
(here/'sources/sweetgl.c').write_text(gl,encoding='utf-8')
build=(here/'sources/build.sh').read_text(encoding='utf-8')
assert build.count('copy_context_probe')==2
build=build.replace('copy_context_probe;','copy_context_probe bridge_state_probe;').replace('copy_context_probe do','copy_context_probe bridge_state_probe do')
build=build.replace('"$O/copy_context_probe.o"','"$O/copy_context_probe.o" "$O/bridge_state_probe.o"')
(here/'sources/build.sh').write_text(build,encoding='utf-8')
print('CA state candidate prepared; no kernel or device changes')
