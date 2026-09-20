// -[GCDLRUCache containsObjectForKey:] @ 0x10022f528
bool __cdecl -[GCDLRUCache containsObjectForKey:](GCDLRUCache *self, SEL a2, id a3)
{
  id v4; // x20
  int v5; // w21
  bool v6; // w20

  if ( !a3 )
    return 0;
  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = CFDictionaryContainsKey(self->_lru->_dic, v4);
  objc_release(v4);
  v6 = v5 != 0;
  os_unfair_lock_unlock(&self->_lock);
  return v6;
}
