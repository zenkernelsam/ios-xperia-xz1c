"""Create a separate shader/program lifecycle candidate from the proven CA state library."""
import hashlib,json,re,shutil
from pathlib import Path
here=Path(__file__).resolve().parent;prior=here.parent/'lilac-gles-ca-state-20261111'
assert not (here/'sources').exists()
old=json.loads((prior/'source-manifest.json').read_text(encoding='utf-8'))
for name,digest in old['sources'].items():assert hashlib.sha256((prior/name).read_bytes()).hexdigest()==digest,name
shutil.copytree(prior/'sources',here/'sources',ignore=shutil.ignore_patterns('out'))
shutil.copytree(prior/'sources',here/'before',ignore=shutil.ignore_patterns('out'))
for name in ('build-mac.sh','make_ram_image.py','combine_ram_remote.py','test_copy_core.c','test_transfer.c','test_context.c','test_state.c','test_resource_cache.c'):
    shutil.copy2(prior/name,here/name)
shutil.copy2(prior/'final-source-validation.json',here/'prior-source-validation.json')
s=(here/'sources/eagl.c').read_text(encoding='utf-8')
def rep(a,b):
    global s
    assert s.count(a)==1,a;s=s.replace(a,b)
rep('struct { GLuint shader; char sampler[32]; } rect_shaders_[RECT_MAX];',
    'struct { GLuint shader; char sampler[32], compiled_sampler[32]; bool source_rect, compiled_rect; } rect_shaders_[RECT_MAX];')
rep('GLuint fbfetch_shaders_[FBFETCH_MAX];','struct { GLuint shader; bool source_fetch, compiled_fetch; } fbfetch_shaders_[FBFETCH_MAX];')
helper='''
/* Source hints and compiled hints are separate: changing source does not relink a program. */
static void shader_forget(GLuint shader)
{
    for (int i=0;i<n_rect_shaders;)
        if (rect_shaders[i].shader==shader) rect_shaders[i]=rect_shaders[--n_rect_shaders]; else ++i;
    for (int i=0;i<n_fbfetch_shaders;)
        if (fbfetch_shaders[i].shader==shader) fbfetch_shaders[i]=fbfetch_shaders[--n_fbfetch_shaders]; else ++i;
}
static void shader_reap(void)
{
    for (int i=0;i<n_rect_shaders;)
        if (!glIsShader(rect_shaders[i].shader)) shader_forget(rect_shaders[i].shader); else ++i;
    for (int i=0;i<n_fbfetch_shaders;)
        if (!glIsShader(fbfetch_shaders[i].shader)) shader_forget(fbfetch_shaders[i].shader); else ++i;
}
static bool shader_stage(GLuint shader,const char *sampler,bool fetch)
{
    shader_reap();
    int r=-1,f=-1;
    for(int i=0;i<n_rect_shaders;++i)if(rect_shaders[i].shader==shader)r=i;
    for(int i=0;i<n_fbfetch_shaders;++i)if(fbfetch_shaders[i].shader==shader)f=i;
    if((sampler && r<0 && n_rect_shaders==RECT_MAX)||(fetch && f<0 && n_fbfetch_shaders==FBFETCH_MAX))return false;
    if(sampler && r<0){r=n_rect_shaders++;memset(&rect_shaders[r],0,sizeof(rect_shaders[r]));rect_shaders[r].shader=shader;}
    if(fetch && f<0){f=n_fbfetch_shaders++;memset(&fbfetch_shaders[f],0,sizeof(fbfetch_shaders[f]));fbfetch_shaders[f].shader=shader;}
    if(r>=0){rect_shaders[r].source_rect=sampler!=NULL;snprintf(rect_shaders[r].sampler,sizeof(rect_shaders[r].sampler),"%s",sampler?sampler:"");}
    if(f>=0)fbfetch_shaders[f].source_fetch=fetch;
    return true;
}
static void shader_compiled(GLuint shader,bool success)
{
    for(int i=0;i<n_rect_shaders;){
        if(rect_shaders[i].shader!=shader){++i;continue;}
        rect_shaders[i].compiled_rect=success && rect_shaders[i].source_rect;
        snprintf(rect_shaders[i].compiled_sampler,sizeof(rect_shaders[i].compiled_sampler),"%s",rect_shaders[i].compiled_rect?rect_shaders[i].sampler:"");
        if(!rect_shaders[i].source_rect && !rect_shaders[i].compiled_rect)rect_shaders[i]=rect_shaders[--n_rect_shaders];else ++i;
    }
    for(int i=0;i<n_fbfetch_shaders;){
        if(fbfetch_shaders[i].shader!=shader){++i;continue;}
        fbfetch_shaders[i].compiled_fetch=success && fbfetch_shaders[i].source_fetch;
        if(!fbfetch_shaders[i].source_fetch && !fbfetch_shaders[i].compiled_fetch)fbfetch_shaders[i]=fbfetch_shaders[--n_fbfetch_shaders];else ++i;
    }
}
static void program_forget(GLuint program)
{
    for(int i=0;i<n_rect_programs;)
        if(rect_programs[i].program==program)rect_programs[i]=rect_programs[--n_rect_programs];else ++i;
    if(program<PROG_MAX){prog_units[program]=0;fbfetch_sampler[program]=fbfetch_scale[program]=0;}
}
static void program_reap(void)
{
    for(int i=0;i<n_rect_programs;)
        if(!glIsProgram(rect_programs[i].program))program_forget(rect_programs[i].program);else ++i;
}
GLhandleARB sgl_CreateShaderObjectARB(void *rctx,GLenum type)
{
    SGL_CUR(rctx);shader_reap();GLuint name=glCreateShader(type);if(name)shader_forget(name);return (GLhandleARB)(uintptr_t)name;
}
GLhandleARB sgl_CreateProgramObjectARB(void *rctx)
{
    SGL_CUR(rctx);program_reap();GLuint name=glCreateProgram();if(name)program_forget(name);return (GLhandleARB)(uintptr_t)name;
}
void sgl_UseProgramObjectARB(void *rctx,GLhandleARB program)
{
    SGL_CUR(rctx);GLint prior=0;glGetIntegerv(GL_CURRENT_PROGRAM,&prior);glUseProgram(H(program));
    if(prior>0 && !glIsProgram((GLuint)prior))program_forget((GLuint)prior);
}
void sgl_Uniform1i(void *rctx,GLint location,GLint value)
{
    SGL_CUR(rctx);glUniform1i(location,value);
    GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    if(program>0 && program<PROG_MAX)prog_units[program]=0;
}
void sgl_Uniform1iv(void *rctx,GLint location,GLsizei count,const GLint *value)
{
    SGL_CUR(rctx);glUniform1iv(location,count,value);
    GLint program=0;glGetIntegerv(GL_CURRENT_PROGRAM,&program);
    if(program>0 && program<PROG_MAX)prog_units[program]=0;
}
'''
rep('#define H(o) ((GLuint)(uintptr_t)(o))','#define H(o) ((GLuint)(uintptr_t)(o))\n'+helper)
rep('\t\tglDeleteProgram(H(obj));\n\t} else {\n\t\tglDeleteShader(H(obj));',
    '\t\tglDeleteProgram(H(obj));\n\t\tif (!glIsProgram(H(obj))) program_forget(H(obj));\n\t} else {\n\t\tglDeleteShader(H(obj));\n\t\tif (!glIsShader(H(obj))) shader_forget(H(obj));')
rep('\tif (rect != NULL && n_rect_shaders < RECT_MAX) {','\tchar rect_sampler[32] = {0};\n\tif (rect != NULL) {')
rep('\t\trect_shaders[n_rect_shaders].shader = H(shader);\n\t\tsnprintf(rect_shaders[n_rect_shaders].sampler, sizeof(rect_shaders[0].sampler), "%.*s", (int)l, name);\n\t\tn_rect_shaders++;',
    '\t\tsnprintf(rect_sampler, sizeof(rect_sampler), "%.*s", (int)l, name);')
rep('\tif (strstr(src, "GL_EXT_shader_framebuffer_fetch") != NULL || strstr(src, "gl_LastFragData") != NULL) {\n\t\tsrc = fbfetch_rewrite(src);\n\t\tif (n_fbfetch_shaders < FBFETCH_MAX) {\n\t\t\tfbfetch_shaders[n_fbfetch_shaders++] = H(shader);\n\t\t}\n\t}',
    '\tbool fetch = strstr(src, "GL_EXT_shader_framebuffer_fetch") != NULL || strstr(src, "gl_LastFragData") != NULL;\n\tif (fetch) src = fbfetch_rewrite(src);')
rep('\tglShaderSource(H(shader), 1, &one, NULL);\n\tfree(src);',
    '\tif (sgl_surface_begin()) {\n\t\tglShaderSource(H(shader), 1, &one, NULL);\n\t\tGLenum error = sgl_surface_end();\n\t\tif (!error && !shader_stage(H(shader),rect ? rect_sampler : NULL,fetch))\n\t\t\tsweet_drm_log("sweetgl: shader lifecycle capacity exhausted shader=%u",H(shader));\n\t}\n\tfree(src);')
rep('rect_link(GLuint program)\n{','rect_link(GLuint program)\n{\n\tprogram_reap();')
rep('rect_shaders[i].shader == attached[a] && n_rect_programs < RECT_MAX','rect_shaders[i].shader == attached[a] && rect_shaders[i].compiled_rect && n_rect_programs < RECT_MAX')
rep('glGetUniformLocation(program, rect_shaders[i].sampler);','glGetUniformLocation(program, rect_shaders[i].compiled_sampler);')
rep('if (fbfetch_shaders[i] == attached[a]) {','if (fbfetch_shaders[i].shader == attached[a] && fbfetch_shaders[i].compiled_fetch) {')
rep('\tglGetShaderiv(H(shader), GL_COMPILE_STATUS, &ok);\n\tif (!ok) {','\tglGetShaderiv(H(shader), GL_COMPILE_STATUS, &ok);\n\tshader_compiled(H(shader),ok!=0);\n\tif (!ok) {')
rep('\tif (ok) {\n\t\trect_link(H(program));','\tif (ok) {\n\t\tprogram_forget(H(program));\n\t\trect_link(H(program));')
s+='''
void sweetgl_program_probe_counts(void *opaque,unsigned program,unsigned *shaders,unsigned *programs,unsigned *fetches,unsigned *mask)
{
    sgl_bind(opaque);*shaders=n_rect_shaders;*programs=n_rect_programs;*fetches=n_fbfetch_shaders;*mask=program<PROG_MAX?prog_units[program]:0;
}
'''
(here/'sources/eagl.c').write_text(s,encoding='utf-8')
p=here/'sources/eagl.h';h=p.read_text(encoding='utf-8')
h+='''
GLhandleARB sgl_CreateShaderObjectARB(void *,GLenum);
GLhandleARB sgl_CreateProgramObjectARB(void *);
void sgl_UseProgramObjectARB(void *,GLhandleARB);
void sgl_Uniform1i(void *,GLint,GLint);
void sgl_Uniform1iv(void *,GLint,GLsizei,const GLint *);
''';p.write_text(h,encoding='utf-8')
p=here/'sources/gen-dispatch.py';text=p.read_text(encoding='utf-8')
text=text.replace("'glDeleteObjectARB', 'glGetObjectParameterivARB'","'glCreateShaderObjectARB', 'glCreateProgramObjectARB', 'glUseProgramObjectARB', 'glUniform1i', 'glUniform1iv',\n    'glDeleteObjectARB', 'glGetObjectParameterivARB'")
p.write_text(text,encoding='utf-8')
p=here/'sources/sweetgl.c';text=p.read_text(encoding='utf-8')
text=text.replace('bool sweetgl_bridge_state_selftest(void);','bool sweetgl_bridge_state_selftest(void);\nbool sweetgl_program_lifecycle_selftest(void);')
text=text.replace('if (sweetgl_copy_context_selftest()) sweetgl_bridge_state_selftest();','if (sweetgl_copy_context_selftest() && sweetgl_bridge_state_selftest()) sweetgl_program_lifecycle_selftest();')
p.write_text(text,encoding='utf-8')
p=here/'sources/build.sh';text=p.read_text(encoding='utf-8').replace('bridge_state_probe; do','bridge_state_probe program_lifecycle_probe; do').replace('"$O/bridge_state_probe.o"','"$O/bridge_state_probe.o" "$O/program_lifecycle_probe.o"')
p.write_bytes(text.encode('utf-8'))
print('Program/shader lifetime candidate prepared; only RAM sources, v724 unchanged')
