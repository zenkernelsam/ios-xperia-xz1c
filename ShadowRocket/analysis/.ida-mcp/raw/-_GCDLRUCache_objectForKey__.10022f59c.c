// -[GCDLRUCache objectForKey:] @ 0x10022f59c
id __cdecl -[GCDLRUCache objectForKey:](GCDLRUCache *self, SEL a2, id a3)
{
  id v4; // x21
  void *v5; // x19
  void *v6; // x0
  id v7; // x20

  if ( a3 )
  {
    v4 = objc_retain(a3);
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_lru->_dic, v4));
    objc_release(v4);
    if ( v5 )
    {
      *((CFAbsoluteTime *)v5 + 5) = CFAbsoluteTimeGetCurrent();
      -[_GCDLinkedMap bringNodeToHead:](self->_lru, "bringNodeToHead:", v5);
      os_unfair_lock_unlock(&self->_lock);
      v6 = (void *)*((_QWORD *)v5 + 4);
    }
    else
    {
      os_unfair_lock_unlock(&self->_lock);
      v6 = 0;
    }
    v7 = objc_retain(v6);
    objc_release(v5);
  }
  else
  {
    v7 = 0;
  }
  return objc_autoreleaseReturnValue(v7);
}
