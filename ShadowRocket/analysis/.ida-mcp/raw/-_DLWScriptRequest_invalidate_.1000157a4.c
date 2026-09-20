// -[DLWScriptRequest invalidate] @ 0x1000157a4
void __cdecl -[DLWScriptRequest invalidate](DLWScriptRequest *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21
  NSMutableArray *v5; // x19
  id v6; // x19
  void *v7; // x0
  void *v8; // x20
  __int64 v9; // x21
  void *v10; // x22
  __int128 v11; // [xsp+0h] [xbp-100h] BYREF
  __int128 v12; // [xsp+10h] [xbp-F0h]
  __int128 v13; // [xsp+20h] [xbp-E0h]
  __int128 v14; // [xsp+30h] [xbp-D0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-B8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequest tasks](self, "tasks"));
  v4 = -[NSMutableArray copy](v3, "copy");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptRequest tasks](self, "tasks"));
  -[NSMutableArray removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v13 = 0u;
  v14 = 0u;
  v11 = 0u;
  v12 = 0u;
  v6 = objc_retain(v4);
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
        objc_msgSend(*(id *)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)v10), "invalidate", (_QWORD)v11);
        v10 = (char *)v10 + 1;
      }
      while ( v8 != v10 );
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  objc_release(v6);
}
