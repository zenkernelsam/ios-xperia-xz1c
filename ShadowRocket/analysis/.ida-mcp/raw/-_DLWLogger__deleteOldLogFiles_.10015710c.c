// -[DLWLogger _deleteOldLogFiles] @ 0x10015710c
void __cdecl -[DLWLogger _deleteOldLogFiles](DLWLogger *self, SEL a2)
{
  id v2; // x19
  NSFileManager *v3; // x22
  NSArray *v4; // x20
  id v5; // x21
  __int64 v6; // x1
  void *v7; // x22
  NSArray *v8; // x23
  void *v9; // x0
  void *v10; // x26
  __int64 v11; // x20
  void *i; // x19
  void *v13; // x27
  void *v14; // x28
  unsigned int v15; // w21
  unsigned __int64 v16; // x23
  void *v17; // x21
  void *v18; // x24
  NSFileManager *v19; // x21
  id v20; // [xsp+18h] [xbp-148h]
  NSArray *v21; // [xsp+20h] [xbp-140h]
  void *v22; // [xsp+28h] [xbp-138h]
  __int128 v23; // [xsp+30h] [xbp-130h] BYREF
  __int128 v24; // [xsp+40h] [xbp-120h]
  __int128 v25; // [xsp+50h] [xbp-110h]
  __int128 v26; // [xsp+60h] [xbp-100h]
  id v27; // [xsp+78h] [xbp-E8h] BYREF
  _BYTE v28[128]; // [xsp+80h] [xbp-E0h] BYREF

  v2 = objc_retainAutoreleasedReturnValue(+[DLWPathManager packetTunnelLogsDirectory](&OBJC_CLASS___DLWPathManager, "packetTunnelLogsDirectory"));
  v3 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v27 = 0;
  v4 = objc_retainAutoreleasedReturnValue(-[NSFileManager contentsOfDirectoryAtPath:error:](v3, "contentsOfDirectoryAtPath:error:", v2, &v27));
  v5 = objc_retain(v27);
  objc_release(v3);
  if ( v4 )
  {
    v20 = v5;
    v22 = v2;
    v7 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v6);
    v23 = 0u;
    v24 = 0u;
    v25 = 0u;
    v26 = 0u;
    v21 = v4;
    v8 = objc_retain(v4);
    v9 = -[NSArray countByEnumeratingWithState:objects:count:](
           v8,
           "countByEnumeratingWithState:objects:count:",
           &v23,
           v28,
           16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v24;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v24 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)i);
          if ( (unsigned int)objc_msgSend(v13, "hasPrefix:", CFSTR("PacketTunnel-")) )
          {
            v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "pathExtension"));
            v15 = (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("log"));
            objc_release(v14);
            if ( v15 )
              objc_msgSend(v7, "addObject:", v13);
          }
        }
        v10 = -[NSArray countByEnumeratingWithState:objects:count:](
                v8,
                "countByEnumeratingWithState:objects:count:",
                &v23,
                v28,
                16);
      }
      while ( v10 );
    }
    objc_release(v8);
    v2 = v22;
    if ( (unsigned __int64)objc_msgSend(v7, "count") >= 0xD )
    {
      objc_msgSend(v7, "sortUsingComparator:", &stru_10071C938);
      if ( (unsigned __int64)objc_msgSend(v7, "count") >= 0xD )
      {
        v16 = 12;
        do
        {
          v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "objectAtIndexedSubscript:", v16));
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v22, "stringByAppendingPathComponent:", v17));
          objc_release(v17);
          v19 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
          -[NSFileManager removeItemAtPath:error:](v19, "removeItemAtPath:error:", v18, 0);
          objc_release(v19);
          objc_release(v18);
          ++v16;
        }
        while ( v16 < (unsigned __int64)objc_msgSend(v7, "count") );
      }
    }
    objc_release(v7);
    v5 = v20;
    v4 = v21;
  }
  else
  {
    NSLog(&CFSTR("DLWLogger: Failed to list log directory at %@, error: %@").isa, v2, v5);
  }
  objc_release(v4);
  objc_release(v5);
  objc_release(v2);
}
