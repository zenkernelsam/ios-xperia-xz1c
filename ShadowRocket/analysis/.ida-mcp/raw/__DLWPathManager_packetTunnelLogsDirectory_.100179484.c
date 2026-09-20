// +[DLWPathManager packetTunnelLogsDirectory] @ 0x100179484 size=0x36c
id __cdecl +[DLWPathManager packetTunnelLogsDirectory](id a1, SEL a2)
{
  id v2; // x25
  void *v3; // x21
  void *v4; // x27
  void *v5; // x22
  void *v6; // x19
  NSFileManager *v7; // x22
  unsigned int v8; // w23
  char v9; // w19
  id v10; // x22
  NSFileManager *v11; // x23
  NSFileManager *v12; // x23
  unsigned int v13; // w24
  char v14; // w19
  NSFileManager *v15; // x23
  void *v16; // x20
  NSDirectoryEnumerator *v17; // x24
  NSDirectoryEnumerator *v18; // x21
  void *v19; // x0
  void *v20; // x24
  __int64 v21; // x19
  void *v22; // x23
  void *v23; // x25
  __int64 v24; // x22
  void *v25; // x26
  void *v26; // x27
  NSFileManager *v27; // x28
  NSFileManager *v28; // x24
  id v29; // x25
  id v31; // [xsp+0h] [xbp-150h]
  id v32; // [xsp+8h] [xbp-148h]
  id v33; // [xsp+10h] [xbp-140h] BYREF
  id v34; // [xsp+18h] [xbp-138h] BYREF
  __int128 v35; // [xsp+20h] [xbp-130h] BYREF
  __int128 v36; // [xsp+30h] [xbp-120h]
  __int128 v37; // [xsp+40h] [xbp-110h]
  __int128 v38; // [xsp+50h] [xbp-100h]
  id v39; // [xsp+60h] [xbp-F0h] BYREF
  char v40; // [xsp+6Fh] [xbp-E1h] BYREF
  _BYTE v41[128]; // [xsp+70h] [xbp-E0h] BYREF

  v40 = 0;
  v2 = objc_retainAutoreleasedReturnValue((id)sub_100161974(a1, a2));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "stringByAppendingString:", CFSTR("/TLogs")));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "stringByAppendingString:", CFSTR("/Library/Caches/DebugLogs")));
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v32 = v6;
  v8 = -[NSFileManager fileExistsAtPath:isDirectory:](v7, "fileExistsAtPath:isDirectory:", v6, &v40);
  v9 = v40;
  objc_release(v7);
  if ( v8 && (v9 & 1) != 0 )
  {
    v10 = 0;
  }
  else
  {
    v11 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v39 = 0;
    -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
      v11,
      "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
      v32,
      1,
      0,
      &v39);
    v10 = objc_retain(v39);
    objc_release(v11);
  }
  v12 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v13 = -[NSFileManager fileExistsAtPath:isDirectory:](v12, "fileExistsAtPath:isDirectory:", v4, &v40);
  v14 = v40;
  objc_release(v12);
  if ( v13 && (v14 & 1) != 0 )
  {
    v15 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v16 = v4;
    v17 = objc_retainAutoreleasedReturnValue(-[NSFileManager enumeratorAtPath:](v15, "enumeratorAtPath:", v4));
    objc_release(v15);
    v37 = 0u;
    v38 = 0u;
    v35 = 0u;
    v36 = 0u;
    v18 = objc_retain(v17);
    v19 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
            v18,
            "countByEnumeratingWithState:objects:count:",
            &v35,
            v41,
            16);
    v31 = v2;
    if ( v19 )
    {
      v20 = v19;
      v21 = *(_QWORD *)v36;
      do
      {
        v22 = 0;
        v23 = v10;
        do
        {
          if ( *(_QWORD *)v36 != v21 )
            objc_enumerationMutation(v18);
          v24 = *(_QWORD *)(*((_QWORD *)&v35 + 1) + 8LL * (_QWORD)v22);
          v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "stringByAppendingPathComponent:", v24, v31));
          v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "stringByAppendingPathComponent:", v24));
          v27 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
          v34 = v23;
          -[NSFileManager moveItemAtPath:toPath:error:](v27, "moveItemAtPath:toPath:error:", v25, v26, &v34);
          v10 = objc_retain(v34);
          objc_release(v23);
          objc_release(v27);
          objc_release(v26);
          objc_release(v25);
          v22 = (char *)v22 + 1;
          v23 = v10;
        }
        while ( v20 != v22 );
        v20 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
                v18,
                "countByEnumeratingWithState:objects:count:",
                &v35,
                v41,
                16);
      }
      while ( v20 );
    }
    objc_release(v18);
    v28 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v33 = v10;
    v4 = v16;
    -[NSFileManager removeItemAtPath:error:](v28, "removeItemAtPath:error:", v16, &v33);
    v29 = objc_retain(v33);
    objc_release(v10);
    objc_release(v28);
    objc_release(v18);
    v10 = v29;
    v2 = v31;
  }
  objc_release(v4);
  objc_release(v2);
  objc_release(v10);
  return objc_autoreleaseReturnValue(v32);
}