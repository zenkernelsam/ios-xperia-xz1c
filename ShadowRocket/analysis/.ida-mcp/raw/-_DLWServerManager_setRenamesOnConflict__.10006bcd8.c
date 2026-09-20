// -[DLWServerManager setRenamesOnConflict:] @ 0x10006bcd8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWServerManager setRenamesOnConflict:](DLWServerManager *self, SEL a2, bool a3)
{
  _BOOL8 v3; // x20
  NSMutableArray *v5; // x21
  void *v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x22
  void *v10; // x23
  __int128 v11; // [xsp+0h] [xbp-100h] BYREF
  __int128 v12; // [xsp+10h] [xbp-F0h]
  __int128 v13; // [xsp+20h] [xbp-E0h]
  __int128 v14; // [xsp+30h] [xbp-D0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-B8h] BYREF

  v3 = a3;
  os_unfair_lock_lock(&self->_lock);
  -[DLWServerIndexManager setRenamesOnConflict:](self->_indexManager, "setRenamesOnConflict:", v3);
  -[DLWServerIndexManager removeAllObjects](self->_indexManager, "removeAllObjects");
  v13 = 0u;
  v14 = 0u;
  v11 = 0u;
  v12 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers", 0));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableArray reverseObjectEnumerator](v5, "reverseObjectEnumerator"));
  objc_release(v5);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v12;
    do
    {
      v10 = 0;
      do
      {
        if ( *(_QWORD *)v12 != v9 )
          objc_enumerationMutation(v6);
        -[DLWServerIndexManager addServer:](
          self->_indexManager,
          "addServer:",
          *(_QWORD *)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)v10));
        v10 = (char *)v10 + 1;
      }
      while ( v8 != v10 );
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  os_unfair_lock_unlock(&self->_lock);
}
