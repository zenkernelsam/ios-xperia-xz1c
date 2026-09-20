// -[GCDLRUCache removeObjectForKey:] @ 0x10022f9c4
void __cdecl -[GCDLRUCache removeObjectForKey:](GCDLRUCache *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x20
  NSObject *v6; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-48h] BYREF
  id v8; // [xsp+28h] [xbp-28h]

  if ( a3 )
  {
    v4 = objc_retain(a3);
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_lru->_dic, v4));
    objc_release(v4);
    if ( v5 )
    {
      -[_GCDLinkedMap removeNode:](self->_lru, "removeNode:", v5);
      v6 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(-2, 0));
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_10022FAB8;
      block[3] = &unk_100718448;
      v8 = objc_retain(v5);
      dispatch_async(v6, block);
      objc_release(v6);
      objc_release(v8);
    }
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v5);
  }
}
