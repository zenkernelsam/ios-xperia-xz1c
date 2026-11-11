#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
struct _mesa_HashTable {unsigned MaxKey;bool alloc_via_idalloc;};
struct shared {struct _mesa_HashTable ShaderObjects;};
struct gl_context {struct shared *Shared;};
struct st_context {struct gl_context *ctx;};
static unsigned lock_depth,locks,enables;
static void _mesa_HashLockMutex(struct _mesa_HashTable *t){assert(t&&!lock_depth);lock_depth=1;++locks;}
static void _mesa_HashUnlockMutex(struct _mesa_HashTable *t){assert(t&&lock_depth==1);lock_depth=0;}
#include "mesa-enable-body.inc"
#include "name-init-body.inc"
int main(void){
    struct shared shared={0};struct gl_context gl={&shared};struct st_context st={&gl};
    assert(sweetgl_prepare_shader_names(&st,true)&&shared.ShaderObjects.alloc_via_idalloc&&locks==2&&!lock_depth);++enables;
    shared.ShaderObjects=(struct _mesa_HashTable){.MaxKey=3};unsigned before=locks;
    assert(!sweetgl_prepare_shader_names(&st,true)&&!shared.ShaderObjects.alloc_via_idalloc&&locks==before+1);
    shared.ShaderObjects=(struct _mesa_HashTable){0};before=locks;
    assert(!sweetgl_prepare_shader_names(&st,false)&&!shared.ShaderObjects.alloc_via_idalloc&&locks==before);
    assert(!sweetgl_prepare_shader_names(NULL,true));st.ctx=NULL;assert(!sweetgl_prepare_shader_names(&st,true));
    st.ctx=&gl;gl.Shared=NULL;assert(!sweetgl_prepare_shader_names(&st,true));
    assert(enables==1&&!lock_depth);
    puts("Actual frontend initializer + actual Mesa EnableNameReuse body ASan/UBSan: fresh/empty private only, non-empty/shared/null skipped, no nested mutex; host API integration only, actual IDs pending GPU");
}
