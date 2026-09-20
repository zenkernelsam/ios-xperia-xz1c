// -[DLWScriptScheduler removeAll] @ 0x1001c423c
void __cdecl -[DLWScriptScheduler removeAll](DLWScriptScheduler *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  NSMutableDictionary *v5; // x21
  void *v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x22
  void *v10; // x23
  NSMutableDictionary *v11; // x19
  __int128 v12; // [xsp+0h] [xbp-100h] BYREF
  __int128 v13; // [xsp+10h] [xbp-F0h]
  __int128 v14; // [xsp+20h] [xbp-E0h]
  __int128 v15; // [xsp+30h] [xbp-D0h]
  _BYTE v16[128]; // [xsp+48h] [xbp-B8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
  v4 = -[NSMutableDictionary count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    v14 = 0u;
    v15 = 0u;
    v12 = 0u;
    v13 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks", 0));
    v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](v5, "objectEnumerator"));
    objc_release(v5);
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v13;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v13 != v9 )
            objc_enumerationMutation(v6);
          objc_msgSend(*(id *)(*((_QWORD *)&v12 + 1) + 8LL * (_QWORD)v10), "invalidate");
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
      }
      while ( v8 );
    }
    objc_release(v6);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptScheduler tasks](self, "tasks"));
    -[NSMutableDictionary removeAllObjects](v11, "removeAllObjects");
    objc_release(v11);
  }
}
