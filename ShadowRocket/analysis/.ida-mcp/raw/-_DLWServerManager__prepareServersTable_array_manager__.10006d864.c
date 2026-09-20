// -[DLWServerManager _prepareServersTable:array:manager:] @ 0x10006d864
void __cdecl -[DLWServerManager _prepareServersTable:array:manager:](
        DLWServerManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v7; // x19
  id v8; // x21
  id v9; // x20
  id v10; // x21
  void *v11; // x0
  void *v12; // x22
  __int64 v13; // x25
  void *i; // x26
  void *v15; // x23
  void *v16; // x24
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+48h] [xbp-D8h] BYREF

  v7 = objc_retain(a3);
  v8 = objc_retain(a4);
  v9 = objc_retain(a5);
  objc_msgSend(v7, "removeAllObjects");
  objc_msgSend(v9, "removeAllObjects");
  v19 = 0u;
  v20 = 0u;
  v17 = 0u;
  v18 = 0u;
  v10 = objc_retain(v8);
  v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
  if ( v11 )
  {
    v12 = v11;
    v13 = *(_QWORD *)v18;
    do
    {
      for ( i = 0; i != v12; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v18 != v13 )
          objc_enumerationMutation(v10);
        v15 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "uuid", (_QWORD)v17));
        objc_msgSend(v7, "setObject:forKeyedSubscript:", v15, v16);
        objc_release(v16);
        objc_msgSend(v9, "addServer:", v15);
      }
      v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    }
    while ( v12 );
  }
  objc_release(v10);
  objc_release(v9);
  objc_release(v10);
  objc_release(v7);
}
