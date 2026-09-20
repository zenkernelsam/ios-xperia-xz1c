// -[DLWServerManager moveServers:virtualServer:] @ 0x100070210
void __cdecl -[DLWServerManager moveServers:virtualServer:](DLWServerManager *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x20
  id v8; // x21
  void *v9; // x0
  void *v10; // x22
  __int64 v11; // x27
  void *i; // x28
  void *v13; // x23
  void *v14; // x24
  void *v15; // x25
  unsigned __int8 v16; // w26
  NSUUID *v17; // x24
  NSString *v18; // x25
  void *v19; // x24
  __int128 v20; // [xsp+0h] [xbp-120h] BYREF
  __int128 v21; // [xsp+10h] [xbp-110h]
  __int128 v22; // [xsp+20h] [xbp-100h]
  __int128 v23; // [xsp+30h] [xbp-F0h]
  _BYTE v24[128]; // [xsp+40h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  os_unfair_lock_lock(&self->_lock);
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v8 = objc_retain(v6);
  v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
  if ( v9 )
  {
    v10 = v9;
    v11 = *(_QWORD *)v21;
    do
    {
      for ( i = 0; i != v10; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v21 != v11 )
          objc_enumerationMutation(v8);
        v13 = *(void **)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)i);
        if ( ((unsigned int)objc_msgSend(v13, "isSubscribe", (_QWORD)v20) & 1) == 0 )
        {
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "data"));
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
          v16 = (unsigned __int8)objc_msgSend(v14, "isEqualToString:", v15);
          objc_release(v15);
          objc_release(v14);
          if ( (v16 & 1) == 0 )
          {
            -[DLWServerManager _removeServerObject:](self, "_removeServerObject:", v13);
            v17 = objc_retainAutoreleasedReturnValue(+[NSUUID UUID](&OBJC_CLASS___NSUUID, "UUID"));
            v18 = objc_retainAutoreleasedReturnValue(-[NSUUID UUIDString](v17, "UUIDString"));
            objc_msgSend(v13, "setUuid:", v18);
            objc_release(v18);
            objc_release(v17);
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "host"));
            objc_msgSend(v13, "setData:", v19);
            objc_release(v19);
            -[DLWServerManager _indexServerObject:](self, "_indexServerObject:", v13);
          }
        }
      }
      v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
    }
    while ( v10 );
  }
  objc_release(v8);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v7);
  objc_release(v8);
}
