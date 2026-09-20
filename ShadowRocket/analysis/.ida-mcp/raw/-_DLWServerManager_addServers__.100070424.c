// -[DLWServerManager addServers:] @ 0x100070424
void __cdecl -[DLWServerManager addServers:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x20
  DLWSentinel *v5; // x21
  NSMutableArray *v6; // x21
  void *v7; // x22
  id v8; // x21
  void *v9; // x0
  void *v10; // x22
  __int64 v11; // x27
  void *i; // x28
  void *v13; // x24
  NSMutableDictionary *v14; // x25
  void *v15; // x26
  void *v16; // x23
  id v17; // x21
  void *v18; // x0
  void *v19; // x22
  __int64 v20; // x23
  void *j; // x24
  __int128 v22; // [xsp+0h] [xbp-1E0h] BYREF
  __int128 v23; // [xsp+10h] [xbp-1D0h]
  __int128 v24; // [xsp+20h] [xbp-1C0h]
  __int128 v25; // [xsp+30h] [xbp-1B0h]
  __int128 v26; // [xsp+40h] [xbp-1A0h] BYREF
  __int128 v27; // [xsp+50h] [xbp-190h]
  __int128 v28; // [xsp+60h] [xbp-180h]
  __int128 v29; // [xsp+70h] [xbp-170h]
  _BYTE v30[128]; // [xsp+80h] [xbp-160h] BYREF
  _BYTE v31[128]; // [xsp+100h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServerManager sentinel](self, "sentinel"));
  -[DLWSentinel increase](v5, "increase");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager servers](self, "servers"));
  v7 = -[NSMutableArray count](v6, "count");
  objc_release(v6);
  if ( v7 )
  {
    v24 = 0u;
    v25 = 0u;
    v22 = 0u;
    v23 = 0u;
    v8 = objc_retain(v4);
    v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v22, v30, 16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v23;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v23 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)i);
          v14 = objc_retainAutoreleasedReturnValue(-[DLWServerManager serversTable](self, "serversTable", (_QWORD)v22));
          v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "uuid"));
          v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v14, "objectForKeyedSubscript:", v15));
          objc_release(v15);
          objc_release(v14);
          if ( v16 )
          {
            if ( v16 != v13 )
              objc_msgSend(v16, "moveServer:", v13);
            -[DLWServerManager _updateServerObject:](self, "_updateServerObject:", v16);
          }
          else
          {
            -[DLWServerManager _addServerObject:](self, "_addServerObject:", v13);
          }
          objc_release(v16);
        }
        v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v22, v30, 16);
      }
      while ( v10 );
    }
  }
  else
  {
    v28 = 0u;
    v29 = 0u;
    v26 = 0u;
    v27 = 0u;
    v17 = objc_retain(v4);
    v18 = objc_msgSend(v17, "countByEnumeratingWithState:objects:count:", &v26, v31, 16);
    if ( v18 )
    {
      v19 = v18;
      v20 = *(_QWORD *)v27;
      do
      {
        for ( j = 0; j != v19; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v27 != v20 )
            objc_enumerationMutation(v17);
          -[DLWServerManager _addServerObject:](
            self,
            "_addServerObject:",
            *(_QWORD *)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)j));
        }
        v19 = objc_msgSend(v17, "countByEnumeratingWithState:objects:count:", &v26, v31, 16);
      }
      while ( v19 );
    }
  }
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v4);
}
