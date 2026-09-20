// -[DLWServerManager cloudJSONServers] @ 0x100073b64
id __cdecl -[DLWServerManager cloudJSONServers](DLWServerManager *self, SEL a2)
{
  id v2; // x20
  __int64 v3; // x1
  void *v4; // x19
  id v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x23
  void *i; // x24
  void *v10; // x22
  void *v11; // x22
  __int128 v13; // [xsp+0h] [xbp-110h] BYREF
  __int128 v14; // [xsp+10h] [xbp-100h]
  __int128 v15; // [xsp+20h] [xbp-F0h]
  __int128 v16; // [xsp+30h] [xbp-E0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-C8h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(-[DLWServerManager all](self, "all"));
  v4 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v3);
  v13 = 0u;
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v5 = objc_retain(v2);
  v6 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v14;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v14 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(void **)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v10, "supportsCloud", (_QWORD)v13) )
        {
          v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "JSONDictionary"));
          objc_msgSend(v4, "addObject:", v11);
          objc_release(v11);
        }
      }
      v7 = objc_msgSend(v5, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
    }
    while ( v7 );
  }
  objc_release(v5);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v4);
}
