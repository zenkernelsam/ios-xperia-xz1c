// +[DLWPathManager luaFiles] @ 0x100179d50
id __cdecl +[DLWPathManager luaFiles](id a1, SEL a2)
{
  void *v3; // x19
  void *v4; // x20
  NSFileManager *v5; // x21
  NSDirectoryEnumerator *v6; // x22
  NSDirectoryEnumerator *v7; // x21
  void *v8; // x0
  void *v9; // x23
  __int64 v10; // x28
  void *i; // x27
  void *v12; // x24
  void *v13; // x24
  NSFileManager *v14; // x25
  NSDictionary *v15; // x26
  NSDictionary *v16; // x25
  void *v17; // x22
  __int128 v19; // [xsp+0h] [xbp-140h] BYREF
  __int128 v20; // [xsp+10h] [xbp-130h]
  __int128 v21; // [xsp+20h] [xbp-120h]
  __int128 v22; // [xsp+30h] [xbp-110h]
  _QWORD v23[2]; // [xsp+40h] [xbp-100h] BYREF
  _QWORD v24[2]; // [xsp+50h] [xbp-F0h] BYREF
  _BYTE v25[128]; // [xsp+60h] [xbp-E0h] BYREF

  v3 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, a2);
  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a1, "luaDirectory"));
  v5 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSFileManager enumeratorAtPath:](v5, "enumeratorAtPath:", v4));
  objc_release(v5);
  v21 = 0u;
  v22 = 0u;
  v19 = 0u;
  v20 = 0u;
  v7 = objc_retain(v6);
  v8 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
         v7,
         "countByEnumeratingWithState:objects:count:",
         &v19,
         v25,
         16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v20;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v20 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v12, "hasSuffix:", CFSTR(".lua"), (_QWORD)v19) )
        {
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "stringByAppendingPathComponent:", v12));
          v14 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
          v15 = objc_retainAutoreleasedReturnValue(-[NSFileManager attributesOfItemAtPath:error:](v14, "attributesOfItemAtPath:error:", v13, 0));
          objc_release(v14);
          v23[0] = CFSTR("file");
          v23[1] = CFSTR("attributes");
          v24[0] = v13;
          v24[1] = v15;
          v16 = objc_retainAutoreleasedReturnValue(
                  +[NSDictionary dictionaryWithObjects:forKeys:count:](
                    &OBJC_CLASS___NSDictionary,
                    "dictionaryWithObjects:forKeys:count:",
                    v24,
                    v23,
                    2));
          objc_msgSend(v3, "addObject:", v16);
          objc_release(v16);
          objc_release(v15);
          objc_release(v13);
        }
      }
      v9 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
             v7,
             "countByEnumeratingWithState:objects:count:",
             &v19,
             v25,
             16);
    }
    while ( v9 );
  }
  objc_release(v7);
  v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v3, "sortedArrayUsingComparator:", &stru_10071CFF0));
  objc_release(v7);
  objc_release(v4);
  objc_release(v3);
  return objc_autoreleaseReturnValue(v17);
}
