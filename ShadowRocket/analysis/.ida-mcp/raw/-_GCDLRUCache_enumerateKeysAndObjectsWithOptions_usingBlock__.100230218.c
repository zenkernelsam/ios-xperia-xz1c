// -[GCDLRUCache enumerateKeysAndObjectsWithOptions:usingBlock:] @ 0x100230218
void __cdecl -[GCDLRUCache enumerateKeysAndObjectsWithOptions:usingBlock:](
        GCDLRUCache *self,
        SEL a2,
        unsigned __int64 a3,
        id a4)
{
  id v6; // x20
  __int64 v7; // x9
  _QWORD *v8; // x0
  _QWORD *v9; // x22
  __int64 v10; // x23
  void *v11; // x21
  char v12; // [xsp+Fh] [xbp-31h] BYREF

  v6 = objc_retain(a4);
  v12 = 0;
  os_unfair_lock_lock(&self->_lock);
  v7 = 24;
  if ( a3 == 2 )
    v7 = 32;
  v8 = objc_retain(*(id *)((char *)&self->_lru->super.isa + v7));
  if ( v8 )
  {
    v9 = v8;
    if ( a3 == 2 )
      v10 = 1;
    else
      v10 = 2;
    do
    {
      v11 = v9;
      (*((void (__fastcall **)(id, _QWORD, _QWORD, char *))v6 + 2))(v6, v9[3], v9[4], &v12);
      v9 = objc_retain((id)v9[v10]);
      objc_release(v11);
    }
    while ( v9 && (v12 & 1) == 0 );
    objc_release(v9);
  }
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
}
