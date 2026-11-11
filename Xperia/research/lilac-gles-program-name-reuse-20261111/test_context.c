#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <pthread.h>
struct st_context {void *frontend_context;};
struct sweetgl_ctx {struct st_context *st;int api;uint64_t identity;};
struct st_context_attribs {int profile,major,minor;};
enum st_context_error {ST_CONTEXT_SUCCESS};
enum {API_OPENGLES2=1};
static void *fscreen=(void *)1;
static pthread_mutex_t init_lock=PTHREAD_MUTEX_INITIALIZER;
static uint64_t next_context_identity=1;
static __thread struct sweetgl_ctx *current_context;
static __thread struct st_context *actual_current;
static bool fail_create,fail_current;
static unsigned created,destroyed;
static bool sweetgl_init(void){return true;}
static void sweet_drm_log(const char *fmt,...){(void)fmt;}
static struct st_context *st_api_create_context(void *screen,const struct st_context_attribs *a,enum st_context_error *e,struct st_context *share){
    assert(screen==fscreen&&a->profile==API_OPENGLES2&&(a->major==2||a->major==3)&&e);(void)share;
    if(fail_create)return NULL;++created;return calloc(1,sizeof(struct st_context));
}
static bool st_api_make_current(struct st_context *c,void *draw,void *read){assert(!draw&&!read);if(fail_current)return false;actual_current=c;return true;}
static struct st_context *st_api_get_current(void){return actual_current;}
static void st_destroy_context(struct st_context *c){assert(c);++destroyed;free(c);}
static bool sweetgl_prepare_shader_names(struct st_context *st,bool fresh){assert(st);return fresh;}
#include "context-bodies.inc"
int main(void){
    struct sweetgl_ctx *a=sweetgl_create(2,NULL),*b=sweetgl_create(3,NULL);assert(a&&b&&a->identity&&a->identity!=b->identity);
    assert(sweetgl_make_current(a)&&sweetgl_current_identity()==a->identity);
    fail_current=true;assert(!sweetgl_make_current(b)&&sweetgl_current_identity()==a->identity);fail_current=false;
    struct st_context foreign={0};actual_current=&foreign;assert(!sweetgl_current_identity());
    assert(sweetgl_make_current(b)&&sweetgl_current_identity()==b->identity);sweetgl_destroy(a);assert(sweetgl_current_identity()==b->identity);
    sweetgl_destroy(b);assert(!current_context&&!actual_current&&!sweetgl_current_identity());
    fail_create=true;assert(!sweetgl_create(2,NULL));fail_create=false;
    next_context_identity=UINT64_MAX;a=sweetgl_create(2,NULL);b=sweetgl_create(2,NULL);
    assert(a->identity==UINT64_MAX&&!b->identity&&!next_context_identity);
    assert(sweetgl_make_current(b)&&!sweetgl_current_identity());sweetgl_destroy(a);sweetgl_destroy(b);
    assert(created==destroyed);
    puts("Actual context lifecycle bodies:unique generation, checked actual current, failed switch keeps prior owner, destruction and exhausted-owner fallback passed ASan/UBSan; host only");
}
