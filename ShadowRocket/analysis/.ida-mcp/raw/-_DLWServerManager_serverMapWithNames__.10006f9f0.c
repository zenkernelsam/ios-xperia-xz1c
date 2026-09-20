// -[DLWServerManager serverMapWithNames:] @ 0x10006f9f0
id __cdecl -[DLWServerManager serverMapWithNames:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x21
  __int64 v5; // x1
  void *v6; // x20
  id v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x27
  void *v11; // x28
  __int64 v12; // x23
  DLWServerIndexManager *v13; // x25
  id v14; // x24
  NSMutableDictionary *v15; // x26
  void *v16; // x25
  __int128 v18; // [xsp+0h] [xbp-120h] BYREF
  __int128 v19; // [xsp+10h] [xbp-110h]
  __int128 v20; // [xsp+20h] [xbp-100h]
  __int128 v21; // [xsp+30h] [xbp-F0h]
  _BYTE v22[128]; // [xsp+40h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v6 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v5);
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v7 = objc_retain(v4);
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v19;
    do
    {
      v11 = 0;
      do
      {
        if ( *(_QWORD *)v19 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(_QWORD *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v11);
        v13 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager", (_QWORD)v18));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager uuidForTitle:](v13, "uuidForTitle:", v12));
        objc_release(v13);
        if ( v14 )
        {
          v15 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable"));
          v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v14));
          objc_release(v15);
          if ( v16 )
            objc_msgSend(v6, "setObject:forKeyedSubscript:", v16, v12);
          objc_release(v16);
        }
        objc_release(v14);
        v11 = (char *)v11 + 1;
      }
      while ( v9 != v11 );
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v6);
}
