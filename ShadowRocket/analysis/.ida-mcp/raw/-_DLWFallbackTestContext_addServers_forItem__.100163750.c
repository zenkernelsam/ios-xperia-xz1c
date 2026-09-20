// -[DLWFallbackTestContext addServers:forItem:] @ 0x100163750
void __cdecl -[DLWFallbackTestContext addServers:forItem:](DLWFallbackTestContext *self, SEL a2, id a3, id a4)
{
  id v6; // x20
  id v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x27
  void *i; // x28
  void *v12; // x23
  void *v13; // x24
  void *v14; // x25
  NSMutableDictionary *itemsByServerId; // x24
  void *v16; // x25
  void *v17; // x24
  __int64 v18; // x1
  NSMutableDictionary *v19; // x25
  void *v20; // x26
  __int128 v21; // [xsp+0h] [xbp-120h] BYREF
  __int128 v22; // [xsp+10h] [xbp-110h]
  __int128 v23; // [xsp+20h] [xbp-100h]
  __int128 v24; // [xsp+30h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+40h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v21 = 0u;
  v22 = 0u;
  v23 = 0u;
  v24 = 0u;
  v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v22;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v22 != v10 )
          objc_enumerationMutation(v6);
        v12 = *(void **)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
        v14 = objc_msgSend(v13, "length");
        objc_release(v13);
        if ( v14 )
        {
          itemsByServerId = self->_itemsByServerId;
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
          v17 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](itemsByServerId, "objectForKeyedSubscript:", v16));
          objc_release(v16);
          if ( !v17 )
          {
            v17 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v18);
            v19 = self->_itemsByServerId;
            v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "uuid"));
            -[NSMutableDictionary setObject:forKeyedSubscript:](v19, "setObject:forKeyedSubscript:", v17, v20);
            objc_release(v20);
            -[NSMutableArray addObject:](self->_mutableServers, "addObject:", v12);
          }
          objc_msgSend(v17, "addObject:", v7);
          objc_release(v17);
        }
      }
      v9 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  objc_release(v6);
}
