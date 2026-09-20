// -[DLWServerManager groupNames] @ 0x100075590
id __cdecl -[DLWServerManager groupNames](DLWServerManager *self, SEL a2)
{
  __int64 v3; // x1
  void *v4; // x19
  DLWServerIndexManager *v5; // x21
  id v6; // x22
  id v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x26
  void *v11; // x27
  __int64 v12; // x23
  NSMutableDictionary *v13; // x24
  void *v14; // x23
  void *v15; // x24
  void *v16; // x25
  __int128 v18; // [xsp+0h] [xbp-120h] BYREF
  __int128 v19; // [xsp+10h] [xbp-110h]
  __int128 v20; // [xsp+20h] [xbp-100h]
  __int128 v21; // [xsp+30h] [xbp-F0h]
  _BYTE v22[128]; // [xsp+48h] [xbp-D8h] BYREF

  os_unfair_lock_lock(&self->_lock);
  v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager indexManager](self, "indexManager"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerIndexManager subscribeIDs](v5, "subscribeIDs"));
  objc_release(v5);
  v20 = 0u;
  v21 = 0u;
  v18 = 0u;
  v19 = 0u;
  v7 = objc_retain(v6);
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
        v13 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable", (_QWORD)v18));
        v14 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", v12));
        objc_release(v13);
        if ( v14 )
        {
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "localizedDescription"));
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "uppercaseString"));
          objc_msgSend(v4, "addObject:", v16);
          objc_release(v16);
          objc_release(v15);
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
  objc_msgSend(v4, "sortUsingComparator:", &stru_100719F48);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v4);
}
