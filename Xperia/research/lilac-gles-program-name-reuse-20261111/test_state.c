#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include "sources/SurfaceCopyRefresh.h"
typedef uint32_t GLuint,GLenum;typedef int GLint,GLsizei;typedef void *id;
typedef struct {int refs;unsigned seed,w,h,pitch;} *IOSurfaceRef;
struct sweetgl_ctx {unsigned identity;GLuint held[16];unsigned unit;};
enum {SGL_SLOTS=1036,GL_TEXTURE_2D=0xde1,GL_ACTIVE_TEXTURE=0x84e0,GL_TEXTURE0=0x84c0,GL_TEXTURE_BINDING_2D=0x8069,
      GL_TEXTURE_SWIZZLE_R=0x8e42,GL_TEXTURE_SWIZZLE_G,GL_TEXTURE_SWIZZLE_B,GL_TEXTURE_SWIZZLE_A,
      GL_ALPHA=0x1906,GL_RED=0x1903,GL_GREEN=0x1904,GL_BLUE=0x1905};
static __thread struct sweetgl_ctx *actual;
static __thread bool fail_switch;
static void CFRelease(IOSurfaceRef s){assert(s->refs>0);--s->refs;}
static bool sweetgl_make_current(struct sweetgl_ctx *c){if(fail_switch)return false;actual=c;return true;}
static void glGetIntegerv(GLenum n,GLint *out){assert(actual);*out=n==GL_ACTIVE_TEXTURE?(int)(GL_TEXTURE0+actual->unit):(int)actual->held[actual->unit];}
static void glBindTexture(GLenum target,GLuint tex){assert(actual&&target==GL_TEXTURE_2D);actual->held[actual->unit]=tex;}
static void glDeleteTextures(GLsizei n,const GLuint *tex){for(int i=0;i<n;++i)for(int u=0;u<16;++u)if(actual->held[u]==tex[i])actual->held[u]=0;}
static void glTexParameteri(GLenum t,GLenum p,GLint v){assert(t==GL_TEXTURE_2D&&p>=GL_TEXTURE_SWIZZLE_R&&p<=GL_TEXTURE_SWIZZLE_A&&v);}
#define SGL_CUR(r) do{if(sgl_current!=(r))sgl_bind(r);}while(0)
#define SGL_POST(n) ((void)(n))
void sgl_bind(void *);
#include "state-bodies.inc"
static void *worker(void *opaque){
    struct sgl_context *c=opaque;
    for(unsigned step=0;step<2000;++step){
        sgl_bind(c);assert(sgl_current==c&&actual==c->ctx);
        sgl_BindTexture(c,GL_TEXTURE_2D,17);
        sgl_BindTexture(c,0x84f5,23+c->ctx->identity);
        assert(unit_2d[0]==17&&unit_rect[0]==23+c->ctx->identity);
        assert(sgl_tgt(GL_TEXTURE_2D)==GL_TEXTURE_2D&&actual->held[0]==17);
        tex_size_bound(GL_TEXTURE_2D,0,100+c->ctx->identity,5);
        set_swizzle(GL_TEXTURE_2D,c->ctx->identity==1);
        assert(tex_w[17]==100+c->ctx->identity&&tex_argb[17]==(c->ctx->identity==1));
        rect_programs[0].program=7;rect_programs[0].scale=c->ctx->identity;
        n_rect_programs=1;prog_units[7]=(uint16_t)c->ctx->identity;
        fbfetch_sampler[7]=(int)c->ctx->identity;fbfetch_pending=c->ctx->identity==1;
    }
    return NULL;
}
int main(void){
    struct sweetgl_ctx native[2]={{.identity=1},{.identity=2}};
    struct sgl_context c[2]={{.ctx=&native[0],.render=sgl_state_create()},{.ctx=&native[1],.render=sgl_state_create()}};
    assert(c[0].render&&c[1].render&&c[0].render!=c[1].render);
    pthread_t th[2];for(unsigned i=0;i<2;++i)assert(!pthread_create(&th[i],NULL,worker,&c[i]));
    for(unsigned i=0;i<2;++i)assert(!pthread_join(th[i],NULL));
    for(unsigned i=0;i<2;++i){sgl_bind(&c[i]);assert(tex_w[17]==101+i&&unit_rect[0]==24+i&&rect_programs[0].scale==1+(int)i&&prog_units[7]==1+i&&fbfetch_sampler[7]==1+(int)i);}
    sgl_bind(&c[0]);fail_switch=true;sgl_bind(&c[1]);assert(sgl_current==&c[0]&&actual==&native[0]);fail_switch=false;
    struct {int refs;unsigned seed,w,h,pitch;} s[2]={{1,0,0,0,0},{1,0,0,0,0}};
    for(unsigned i=0;i<2;++i){sgl_bind(&c[i]);copies[17].surface=(IOSurfaceRef)&s[i];}
    sgl_bind(&c[0]);GLuint tex=17;sgl_DeleteTextures(&c[0],1,&tex);assert(s[0].refs==0&&s[1].refs==1&&unit_2d[0]==0&&tex_argb[17]==0);
    sgl_bind(&c[1]);assert(copies[17].surface==(IOSurfaceRef)&s[1]&&unit_2d[0]==17);
    sgl_bind(NULL);for(unsigned i=0;i<2;++i)sgl_state_dispose(c[i].render);assert(s[1].refs==0);
    puts("Actual CA state/body ASan/UBSan: 4000 threaded binds, same GL names, independent units/sizes/swizzle/program/copy registry; context migration, failed switch, delete isolation and paired release PASS (host only)");
}
