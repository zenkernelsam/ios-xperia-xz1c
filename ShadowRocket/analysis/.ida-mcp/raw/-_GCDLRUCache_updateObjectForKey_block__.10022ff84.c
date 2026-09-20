// -[GCDLRUCache updateObjectForKey:block:] @ 0x10022ff84
void __cdecl -[GCDLRUCache updateObjectForKey:block:](GCDLRUCache *self, SEL a2, id a3, id a4)
{
  id v6; // x0
  void (__fastcall **v7)(_QWORD, _QWORD); // x19
  id v8; // x22
  _QWORD *v9; // x21

  v6 = objc_retain(a4);
  v7 = (void (__fastcall **)(_QWORD, _QWORD))v6;
  if ( a3 && v6 )
  {
    v8 = objc_retain(a3);
    os_unfair_lock_lock(&self->_lock);
    v9 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_lru->_dic, v8));
    objc_release(v8);
    if ( v9 )
      v7[2](v7, v9[4]);
    os_unfair_lock_unlock(&self->_lock);
    objc_release(v9);
  }
  objc_release(v7);
}
