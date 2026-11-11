#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>
enum pipe_format {FORMAT_A=1,FORMAT_B};
struct pipe_resource {int refs;};
static void pipe_resource_reference(struct pipe_resource **dst,struct pipe_resource *src)
{
    if(src)assert(__atomic_add_fetch(&src->refs,1,__ATOMIC_SEQ_CST)>1);
    if(*dst)assert(__atomic_sub_fetch(&(*dst)->refs,1,__ATOMIC_SEQ_CST)>=1);
    *dst=src;
}
#include "resource-bodies.inc"
static struct pipe_resource res[64];
static void *worker(void *opaque)
{
    unsigned offset=(unsigned)(uintptr_t)opaque;
    for(unsigned step=0;step<2000;++step){
        unsigned id=(step+offset)%64;
        struct surf_res key={.id=id,.format=FORMAT_A,.w=7,.h=5,.pitch=28,.base=0x10000+id*4096};
        surf_res_put(&key,&res[id]);
        struct pipe_resource *hit=surf_res_get(&key);
        if(hit){assert(hit==&res[id]);pipe_resource_reference(&hit,NULL);}
        key.pitch=32;assert(!surf_res_get(&key));
    }
    return NULL;
}
int main(void)
{
    for(unsigned i=0;i<64;++i)res[i].refs=1;
    pthread_t th[2];for(unsigned i=0;i<2;++i)assert(!pthread_create(&th[i],NULL,worker,(void *)(uintptr_t)(i*31)));
    for(unsigned i=0;i<2;++i)assert(!pthread_join(th[i],NULL));
    for(unsigned i=0;i<SURF_RES_MAX;++i)pipe_resource_reference(&surf_res[i].res,NULL);
    for(unsigned i=0;i<64;++i)assert(res[i].refs==1);
    puts("Actual shared screen resource cache bodies: 4000 concurrent put/get/eviction, exact key rejection and balanced references PASS; host only");
}
