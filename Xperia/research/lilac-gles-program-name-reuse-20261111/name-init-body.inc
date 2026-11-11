static bool sweetgl_prepare_shader_names(struct st_context *st,bool fresh)
{
    if(!fresh || !st || !st->ctx || !st->ctx->Shared)return false;
    struct _mesa_HashTable *names=&st->ctx->Shared->ShaderObjects;
    _mesa_HashLockMutex(names);
    bool empty=names->MaxKey==0;
    _mesa_HashUnlockMutex(names);
    /* EnableNameReuse owns this same mutex; never call it while holding the lock. */
    if(empty)_mesa_HashEnableNameReuse(names);
    return empty && names->alloc_via_idalloc;
}
