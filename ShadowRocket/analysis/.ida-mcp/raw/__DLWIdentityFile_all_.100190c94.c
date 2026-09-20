// +[DLWIdentityFile all] @ 0x100190c94
id __cdecl +[DLWIdentityFile all](id a1, SEL a2)
{
  void *v2; // x21
  void *v3; // x20
  NSFileManager *v4; // x21
  unsigned __int8 v5; // w22
  NSFileManager *v6; // x21
  NSFileManager *v7; // x21
  NSDirectoryEnumerator *v8; // x22
  __int64 v9; // x1
  void *v10; // x21
  NSDirectoryEnumerator *v11; // x22
  void *v12; // x0
  void *v13; // x24
  __int64 v14; // x27
  void *i; // x19
  void *v16; // x25
  DLWIdentityFile *v17; // x26
  void *v18; // x25
  DLWIdentityFile *v19; // x26
  id v21; // [xsp+8h] [xbp-138h]
  __int128 v22; // [xsp+10h] [xbp-130h] BYREF
  __int128 v23; // [xsp+20h] [xbp-120h]
  __int128 v24; // [xsp+30h] [xbp-110h]
  __int128 v25; // [xsp+40h] [xbp-100h]
  __int64 v26; // [xsp+58h] [xbp-E8h] BYREF
  _BYTE v27[128]; // [xsp+60h] [xbp-E0h] BYREF

  v21 = objc_retainAutoreleasedReturnValue((id)sub_100161974(a1, a2));
  v2 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "URLByAppendingPathComponent:", CFSTR("Keys")));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "path"));
  objc_release(v2);
  v4 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v5 = -[NSFileManager fileExistsAtPath:](v4, "fileExistsAtPath:", v3);
  objc_release(v4);
  if ( (v5 & 1) == 0 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v26 = 0;
    -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
      v6,
      "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
      v3,
      1,
      0,
      &v26);
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v8 = objc_retainAutoreleasedReturnValue(-[NSFileManager enumeratorAtPath:](v7, "enumeratorAtPath:", v3));
  objc_release(v7);
  v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v9);
  v22 = 0u;
  v23 = 0u;
  v24 = 0u;
  v25 = 0u;
  v11 = objc_retain(v8);
  v12 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
          v11,
          "countByEnumeratingWithState:objects:count:",
          &v22,
          v27,
          16);
  if ( v12 )
  {
    v13 = v12;
    v14 = *(_QWORD *)v23;
    do
    {
      for ( i = 0; i != v13; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v23 != v14 )
          objc_enumerationMutation(v11);
        v16 = *(void **)(*((_QWORD *)&v22 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v16, "hasSuffix:", CFSTR(".key")) )
        {
          v17 = objc_alloc(&OBJC_CLASS___DLWIdentityFile);
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "stringByDeletingPathExtension"));
          v19 = -[DLWIdentityFile initWithName:](v17, "initWithName:", v18);
          objc_msgSend(v10, "addObject:", v19);
          objc_release(v19);
          objc_release(v18);
        }
      }
      v13 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
              v11,
              "countByEnumeratingWithState:objects:count:",
              &v22,
              v27,
              16);
    }
    while ( v13 );
  }
  objc_release(v11);
  objc_release(v11);
  objc_release(v3);
  objc_release(v21);
  return objc_autoreleaseReturnValue(v10);
}
