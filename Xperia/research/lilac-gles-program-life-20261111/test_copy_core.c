#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sources/SurfaceCopyRefresh.h"
struct peer {uint8_t *source,texture[512];uint32_t seed;unsigned alloc,release,locks,unlocks,uploads;
    int memory_fail,lock_fail,read_fail,unlock_fail,change_during_read,change_during_upload,gl_fail;size_t last_bytes;};
static uint32_t seed(void *v){return ((struct peer *)v)->seed;}
static int lock(void *v){struct peer *p=v;++p->locks;return p->lock_fail;}
static int unlock(void *v){struct peer *p=v;++p->unlocks;return p->unlock_fail;}
static void *allocate(void *v,size_t bytes){struct peer *p=v;++p->alloc;p->last_bytes=bytes;return p->memory_fail?NULL:malloc(bytes);}
static void release(void *v,void *data,size_t bytes){struct peer *p=v;assert(bytes==p->last_bytes);++p->release;free(data);}
static int read(void *v,void *data,size_t bytes){struct peer *p=v;if(p->read_fail)return -1;memcpy(data,p->source,bytes);if(p->change_during_read)++p->seed;return 0;}
static uint32_t upload(void *v,const void *data,const struct scu_shape *shape,bool reuse){
    struct peer *p=v;++p->uploads;(void)reuse;assert(data!=p->source&&shape->width*shape->height*shape->bpe==512);
    if(p->gl_fail)return 0x502;
    uint8_t first=((const uint8_t *)data)[0];
    if(p->change_during_upload){p->source[0]^=255;++p->seed;assert(((const uint8_t *)data)[0]==first);}
    memcpy(p->texture,data,512);return 0;
}
int main(void){
    struct peer p={0};p.source=malloc(512);assert(p.source);memset(p.source,0x42,512);p.seed=2;
    struct scu_ops ops={&p,seed,lock,unlock,allocate,release,read,upload};
    struct scu_shape shape={256,1,672,2,512,0x190a,0x1401,true,11,23};struct scu_cache state={0};
    struct scu_result r=scu_update(&ops,&shape,&state,1,false);
    assert(r.status==SCU_UPLOADED&&r.bytes==512&&r.nonzero==512&&state.state.seed==2&&p.uploads==1&&!memcmp(p.texture,p.source,512));
    r=scu_update(&ops,&shape,&state,2,false);assert(r.status==SCU_SKIPPED&&p.alloc==1&&p.uploads==1);
    p.seed=3;memset(p.source,0x93,512);r=scu_update(&ops,&shape,&state,3,false);
    assert(r.status==SCU_UPLOADED&&state.state.seed==3&&p.uploads==2&&p.texture[0]==0x93);
    unsigned before=p.uploads;uint32_t last=state.state.seed;
    for(unsigned failure=0;failure<6;++failure){
        ++p.seed;uint64_t now=1000+failure*(SGL_COPY_RETRY_NS+100);
        p.memory_fail=failure==0;p.lock_fail=failure==1;p.read_fail=failure==2;
        p.unlock_fail=failure==3;p.change_during_read=failure==4;p.gl_fail=failure==5;
        r=scu_update(&ops,&shape,&state,now,false);assert(r.status<0&&state.state.seed==last&&state.state.retry_pending);
        assert(p.texture[0]==0x93);if(failure<5)assert(p.uploads==before);else ++before;
        p.memory_fail=p.lock_fail=p.read_fail=p.unlock_fail=p.change_during_read=p.gl_fail=0;
        if(seed(&p)==state.state.failed_seed)assert(!sgl_copy_needs_refresh(&state.state,p.seed,now+1));
    }
    r=scu_update(&ops,&shape,&state,UINT64_C(10000000000),false);
    assert(r.status==SCU_UPLOADED&&!state.state.retry_pending&&state.state.seed==p.seed);
    ++p.seed;p.change_during_upload=1;
    r=scu_update(&ops,&shape,&state,UINT64_C(11000000000),false);
    assert(r.status==SCU_UPLOADED&&state.state.seed!=p.seed&&p.texture[0]!=p.source[0]);
    assert(sgl_copy_needs_refresh(&state.state,p.seed,UINT64_C(11000000001)));
    p.change_during_upload=0;r=scu_update(&ops,&shape,&state,UINT64_C(11000000002),false);
    assert(r.status==SCU_UPLOADED&&p.texture[0]==p.source[0]&&state.state.seed==p.seed);
    assert(state.images==1&&state.subimages>=3);
    ++shape.context_id;r=scu_update(&ops,&shape,&state,UINT64_C(11500000000),false);
    assert(r.status==SCU_UPLOADED&&!r.reused&&state.images==1&&!state.subimages);
    ++shape.texture_id;r=scu_update(&ops,&shape,&state,UINT64_C(11600000000),false);
    assert(r.status==SCU_UPLOADED&&!r.reused&&state.images==1);
    shape.width=128;shape.height=2;shape.pitch=256;
    r=scu_update(&ops,&shape,&state,UINT64_C(11700000000),false);
    assert(r.status==SCU_UPLOADED&&!r.reused&&state.images==1);
    shape.context_id=0;
    r=scu_update(&ops,&shape,&state,UINT64_C(11800000000),false);assert(r.status==SCU_UPLOADED&&!r.reused);
    r=scu_update(&ops,&shape,&state,UINT64_C(11900000000),false);assert(r.status==SCU_UPLOADED&&!r.reused);
    shape.allocation=511;++p.seed;before=p.uploads;r=scu_update(&ops,&shape,&state,UINT64_C(12000000000),false);
    assert(r.status==SCU_LAYOUT&&p.uploads==before);
    assert(p.alloc==p.release+1); /* one refused allocation produced no buffer */
    free(p.source);
    puts("Actual stable Surface copy core: 512B/pitch672 exact last row, changed/unchanged seeds, immutable private upload snapshot, allocation/lock/read/unlock/seed/GL failures preserve last success, retry and cleanup passed ASan/UBSan; no hardware proof");
}
