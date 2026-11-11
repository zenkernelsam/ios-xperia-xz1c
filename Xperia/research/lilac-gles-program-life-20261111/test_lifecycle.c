#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "sources/SurfaceCopyRefresh.h"
typedef uint32_t GLuint,GLenum;typedef int GLint,GLsizei;typedef uintptr_t GLhandleARB;typedef void *id;
typedef char GLchar,GLcharARB;typedef void *IOSurfaceRef;
enum {SGL_SLOTS=1036,GL_NO_ERROR=0,GL_CURRENT_PROGRAM=0x8b8d,GL_COMPILE_STATUS=0x8b81,GL_LINK_STATUS=0x8b82};
struct sweetgl_ctx {unsigned identity;};
static struct sweetgl_ctx native={1};
static bool shader_alive[2048],program_alive[2048],compiled[2048],linked[2048],delete_shader[2048],delete_program[2048];
static GLuint attached[2048],current_program,next_shader=2,next_program=3;
static char source_text[2048][1024];static unsigned native_error,force_source_error,capacity_logs;
static bool dump_shaders;
static void CFRelease(void *s){(void)s;}
static bool sweetgl_make_current(struct sweetgl_ctx *c){(void)c;return true;}
static unsigned glGetError(void){unsigned e=native_error;native_error=0;return e;}
static bool glIsShader(GLuint s){return s<2048&&shader_alive[s];}
static bool glIsProgram(GLuint p){return p<2048&&program_alive[p];}
static GLuint glCreateShader(GLenum t){(void)t;GLuint s=next_shader;assert(s<2048&&!shader_alive[s]);shader_alive[s]=true;compiled[s]=delete_shader[s]=false;source_text[s][0]=0;return s;}
static GLuint glCreateProgram(void){GLuint p=next_program;assert(p<2048&&!program_alive[p]);program_alive[p]=true;linked[p]=delete_program[p]=false;attached[p]=0;return p;}
static void retire_program(GLuint p){GLuint s=attached[p];program_alive[p]=false;attached[p]=0;if(s&&delete_shader[s])shader_alive[s]=false;}
static void glDeleteProgram(GLuint p){assert(glIsProgram(p));delete_program[p]=true;if(current_program!=p)retire_program(p);}
static void glDeleteShader(GLuint s){assert(glIsShader(s));delete_shader[s]=true;bool held=false;for(unsigned p=0;p<2048;++p)held|=program_alive[p]&&attached[p]==s;if(!held)shader_alive[s]=false;}
static void glUseProgram(GLuint p){GLuint old=current_program;assert(!p||glIsProgram(p));current_program=p;if(old&&old!=p&&delete_program[old])retire_program(old);}
static void glGetIntegerv(GLenum n,GLint *v){assert(n==GL_CURRENT_PROGRAM);*v=(int)current_program;}
static void glUniform1i(GLint location,GLint value){(void)value;if(location==-2)native_error=0x502;}
static void glUniform1iv(GLint loc,GLsizei n,const GLint *v){if(n<0)native_error=0x501;else if(n)glUniform1i(loc,*v);}
static void glShaderSource(GLuint s,GLsizei count,const GLchar **text,const GLint *length){assert(count==1&&!length&&glIsShader(s));if(force_source_error){native_error=force_source_error;return;}snprintf(source_text[s],sizeof(source_text[s]),"%s",*text);}
static void glCompileShader(GLuint s){compiled[s]=!strstr(source_text[s],"bad!")&&(!strstr(source_text[s],"uniform sampler2DRect")||strstr(source_text[s],"#define sampler2DRect"));}
static void glGetShaderiv(GLuint s,GLenum n,GLint *v){assert(glIsShader(s)&&n==GL_COMPILE_STATUS);*v=compiled[s];}
static void glLinkProgram(GLuint p){linked[p]=attached[p]&&compiled[attached[p]];}
static void glGetProgramiv(GLuint p,GLenum n,GLint *v){assert(glIsProgram(p)&&n==GL_LINK_STATUS);*v=linked[p];}
static void glGetAttachedShaders(GLuint p,GLsizei count,GLsizei *n,GLuint *out){assert(count==8||count==4);*n=attached[p]?1:0;if(*n)out[0]=attached[p];}
static GLint glGetUniformLocation(GLuint p,const char *name){(void)p;return !strcmp(name,"sgl_rect_scale")?12:!strcmp(name,"sgl_fb")?13:!strcmp(name,"sgl_fb_scale")?14:9;}
static void glGetShaderInfoLog(GLuint s,GLsizei n,GLsizei *len,char *out){(void)s;(void)len;snprintf(out,n,"expected fixture failure");}
static void glGetShaderSource(GLuint s,GLsizei n,GLsizei *len,char *out){(void)len;snprintf(out,n,"%s",source_text[s]);}
static void glGetProgramInfoLog(GLuint p,GLsizei n,GLsizei *len,char *out){(void)p;(void)len;snprintf(out,n,"expected failed link");}
static void sweet_drm_log(const char *fmt,...){if(strstr(fmt,"capacity exhausted"))++capacity_logs;}
static char *texfn_rewrite(char *s){return s;}
static char *fbfetch_rewrite(char *s){return s;}
#define SGL_CUR(r) do{if(sgl_current!=(r))sgl_bind(r);}while(0)
#define SGL_POST(n) ((void)(n))
void sgl_bind(void *);
#ifdef OLD_LIFECYCLE
#include "old-lifecycle-bodies.inc"
#else
#include "lifecycle-bodies.inc"
#endif
static void upload(void *ctx,GLuint sh,const char *source){const GLcharARB *s=source;sgl_ShaderSourceARB(ctx,(GLhandleARB)(uintptr_t)sh,1,&s,NULL);sgl_CompileShaderARB(ctx,(GLhandleARB)(uintptr_t)sh);}
int main(void){
    struct sgl_context ctx={.ctx=&native,.render=sgl_state_create()};assert(ctx.render);sgl_bind(&ctx);
    const char *rect="uniform sampler2DRect image; void main(){ }";
    const char *plain="uniform sampler2D image; void main(){ }";
#ifdef OLD_LIFECYCLE
    GLuint sh=glCreateShader(1),p=glCreateProgram();attached[p]=sh;
    unsigned failed=999;
    for(unsigned i=0;i<160;++i){upload(&ctx,sh,rect);sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);if(!linked[p]){failed=i;break;}}
    assert(failed==64&&n_rect_shaders==64&&n_rect_programs==64);
    puts("Actual prior lifecycle bodies: same shader/program failed at source 65 after exhausting 64 records; OLD_EXPECTED_FAIL reproduced");
#else
    GLuint sh=(GLuint)(uintptr_t)sgl_CreateShaderObjectARB(&ctx,1),p=(GLuint)(uintptr_t)sgl_CreateProgramObjectARB(&ctx);attached[p]=sh;
    for(unsigned i=0;i<320;++i){bool isrect=i<160||(i&1);upload(&ctx,sh,isrect?rect:plain);prog_units[p]=0x8003;sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(linked[p]&&n_rect_shaders==isrect&&n_rect_programs==isrect&&prog_units[p]==0);}
    upload(&ctx,sh,rect);sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);sgl_UseProgramObjectARB(&ctx,(GLhandleARB)(uintptr_t)p);
    const GLcharARB *new_plain=plain;sgl_ShaderSourceARB(&ctx,(GLhandleARB)(uintptr_t)sh,1,&new_plain,NULL);
    assert(!rect_shaders[0].source_rect&&rect_shaders[0].compiled_rect);sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(n_rect_programs==1);
    prog_units[p]=0x8001;upload(&ctx,sh,"bad!");sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(!linked[p]&&n_rect_programs==1&&prog_units[p]==0x8001);
    upload(&ctx,sh,rect);sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(linked[p]);
    prog_units[p]=0x8001;sgl_Uniform1i(&ctx,9,1);assert(!prog_units[p]);prog_units[p]=0x8001;GLint one=1;sgl_Uniform1iv(&ctx,9,1,&one);assert(!prog_units[p]);
    sgl_Uniform1i(&ctx,-2,0);assert(glGetError()==0x502);
    sgl_DeleteObjectARB(&ctx,(GLhandleARB)(uintptr_t)sh);assert(glIsShader(sh)&&n_rect_shaders==1);
    sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(linked[p]&&n_rect_programs==1);
    sgl_DeleteObjectARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(glIsProgram(p)&&n_rect_programs==1);
    sgl_UseProgramObjectARB(&ctx,(GLhandleARB)0);assert(!glIsProgram(p)&&!glIsShader(sh)&&n_rect_programs==0);
    sh=(GLuint)(uintptr_t)sgl_CreateShaderObjectARB(&ctx,1);p=(GLuint)(uintptr_t)sgl_CreateProgramObjectARB(&ctx);attached[p]=sh;assert(!n_rect_shaders&&!prog_units[p]);
    upload(&ctx,sh,"uniform sampler2D image; void main(){ gl_LastFragData[0]; }");sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(n_fbfetch_shaders==1&&fbfetch_sampler[p]==14);
    sgl_ShaderSourceARB(&ctx,(GLhandleARB)(uintptr_t)sh,1,&new_plain,NULL);assert(!fbfetch_shaders[0].source_fetch&&fbfetch_shaders[0].compiled_fetch);
    sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(fbfetch_sampler[p]==14);
    upload(&ctx,sh,plain);sgl_LinkProgramARB(&ctx,(GLhandleARB)(uintptr_t)p);assert(!n_fbfetch_shaders&&!fbfetch_sampler[p]);
    force_source_error=0x501;const GLcharARB *r=rect;sgl_ShaderSourceARB(&ctx,(GLhandleARB)(uintptr_t)sh,1,&r,NULL);assert(!n_rect_shaders&&sgl_visible_error()==0x501);force_source_error=0;
    sgl_DeleteObjectARB(&ctx,(GLhandleARB)(uintptr_t)p);sgl_DeleteObjectARB(&ctx,(GLhandleARB)(uintptr_t)sh);
    for(unsigned i=0;i<64;++i){next_shader=100+i;GLuint name=(GLuint)(uintptr_t)sgl_CreateShaderObjectARB(&ctx,1);upload(&ctx,name,rect);assert(n_rect_shaders==(int)i+1);}
    for(unsigned i=0;i<160;++i)upload(&ctx,100,rect);assert(n_rect_shaders==64&&!capacity_logs);
    next_shader=164;sh=(GLuint)(uintptr_t)sgl_CreateShaderObjectARB(&ctx,1);upload(&ctx,sh,rect);assert(capacity_logs==1&&n_rect_shaders==64);
    sgl_DeleteObjectARB(&ctx,(GLhandleARB)(uintptr_t)100);upload(&ctx,sh,rect);assert(n_rect_shaders==64&&capacity_logs==1);
    for(unsigned i=101;i<=164;++i)sgl_DeleteObjectARB(&ctx,(GLhandleARB)(uintptr_t)i);assert(!n_rect_shaders);
    puts("Actual lifecycle bodies ASan/UBSan: 320 relinks, staged vs compiled source, failed link keeps live cache, deferred deletion, reused names, scalar/vector sampler masks, native errors, capacity and reclaim PASS; host only");
#endif
    sgl_bind(NULL);sgl_state_dispose(ctx.render);
}
