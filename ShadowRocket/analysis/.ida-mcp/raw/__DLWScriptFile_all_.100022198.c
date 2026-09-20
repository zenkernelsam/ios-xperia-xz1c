// +[DLWScriptFile all] @ 0x100022198
id __cdecl +[DLWScriptFile all](id a1, SEL a2)
{
  __int64 v2; // x0
  __int64 v3; // x1
  void *v4; // x20
  char v5; // w8
  const __CFString *v6; // x21
  char v7; // w22
  NSFileManager *v8; // x24
  NSURL *v9; // x25
  NSURL *v10; // x0
  const __CFString *v11; // x2
  NSURL *v12; // x26
  NSString *v13; // x23
  NSFileManager *v14; // x25
  NSFileManager *v15; // x25
  NSFileManager *v16; // x25
  NSDirectoryEnumerator *v17; // x26
  NSDirectoryEnumerator *v18; // x25
  void *v19; // x0
  void *v20; // x26
  __int64 v21; // x23
  void *i; // x19
  void *v23; // x28
  __int64 v24; // x1
  const __CFString *v25; // x24
  void *v26; // x21
  void *v27; // x27
  NSString *v28; // x20
  void *v29; // x20
  NSString *v30; // x20
  NSString *v32; // [xsp+8h] [xbp-1C8h]
  __int128 v33; // [xsp+10h] [xbp-1C0h] BYREF
  __int128 v34; // [xsp+20h] [xbp-1B0h]
  __int128 v35; // [xsp+30h] [xbp-1A0h]
  __int128 v36; // [xsp+40h] [xbp-190h]
  stat v37; // [xsp+50h] [xbp-180h] BYREF
  __int64 v38; // [xsp+E8h] [xbp-E8h] BYREF
  _BYTE v39[128]; // [xsp+F0h] [xbp-E0h] BYREF

  v2 = objc_opt_new(&OBJC_CLASS___NSMutableArray, a2);
  v4 = (void *)v2;
  v5 = 1;
  v6 = CFSTR(".js");
  do
  {
    v7 = v5;
    if ( (v5 & 1) != 0 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      v9 = objc_retainAutoreleasedReturnValue(-[NSFileManager URLForUbiquityContainerIdentifier:](v8, "URLForUbiquityContainerIdentifier:", 0));
      objc_release(v8);
      if ( !v9 )
        goto LABEL_21;
      v10 = v9;
      v11 = CFSTR("Documents/Script");
    }
    else
    {
      v10 = (NSURL *)objc_retainAutoreleasedReturnValue((id)sub_100161974(v2, v3));
      v9 = v10;
      v11 = CFSTR("Script");
    }
    v12 = objc_retainAutoreleasedReturnValue(-[NSURL URLByAppendingPathComponent:](v10, "URLByAppendingPathComponent:", v11));
    v13 = objc_retainAutoreleasedReturnValue(-[NSURL path](v12, "path"));
    objc_release(v12);
    objc_release(v9);
    v14 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    LOBYTE(v12) = -[NSFileManager fileExistsAtPath:](v14, "fileExistsAtPath:", v13);
    objc_release(v14);
    if ( ((unsigned __int8)v12 & 1) == 0 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
      v38 = 0;
      -[NSFileManager createDirectoryAtPath:withIntermediateDirectories:attributes:error:](
        v15,
        "createDirectoryAtPath:withIntermediateDirectories:attributes:error:",
        v13,
        1,
        0,
        &v38);
      objc_release(v15);
    }
    memset(&v37, 0, sizeof(v37));
    v16 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
    v32 = v13;
    v17 = objc_retainAutoreleasedReturnValue(-[NSFileManager enumeratorAtPath:](v16, "enumeratorAtPath:", v13));
    objc_release(v16);
    v35 = 0u;
    v36 = 0u;
    v33 = 0u;
    v34 = 0u;
    v18 = objc_retain(v17);
    v19 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
            v18,
            "countByEnumeratingWithState:objects:count:",
            &v33,
            v39,
            16);
    if ( v19 )
    {
      v20 = v19;
      v21 = *(_QWORD *)v34;
      do
      {
        for ( i = 0; i != v20; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v34 != v21 )
            objc_enumerationMutation(v18);
          v23 = *(void **)(*((_QWORD *)&v33 + 1) + 8LL * (_QWORD)i);
          if ( (unsigned int)objc_msgSend(v23, "hasSuffix:", v6) )
          {
            v25 = v6;
            v26 = v4;
            v27 = (void *)objc_opt_new(&OBJC_CLASS___DLWScriptFile, v24);
            v28 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingPathComponent:](v32, "stringByAppendingPathComponent:", v23));
            objc_msgSend(v27, "setPath:", v28);
            objc_release(v28);
            v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v27, "path"));
            stat((const char *)objc_msgSend(objc_retainAutorelease(v29), "fileSystemRepresentation"), &v37);
            objc_release(v29);
            if ( (v7 & 1) != 0 )
            {
              v30 = objc_retainAutoreleasedReturnValue(
                      +[NSString stringWithFormat:](
                        &OBJC_CLASS___NSString,
                        "stringWithFormat:",
                        CFSTR("Script/%@"),
                        v23));
              objc_msgSend(v27, "setName:", v30);
              objc_release(v30);
            }
            else
            {
              objc_msgSend(v27, "setName:", v23);
            }
            objc_msgSend(v27, "setIsCloud:", v7 & 1);
            objc_msgSend(v27, "setSize:", v37.st_size);
            v4 = v26;
            objc_msgSend(v26, "addObject:", v27);
            objc_release(v27);
            v6 = v25;
          }
        }
        v20 = -[NSDirectoryEnumerator countByEnumeratingWithState:objects:count:](
                v18,
                "countByEnumeratingWithState:objects:count:",
                &v33,
                v39,
                16);
      }
      while ( v20 );
    }
    objc_release(v18);
    objc_release(v18);
    objc_release(v32);
LABEL_21:
    v5 = 0;
  }
  while ( (v7 & 1) != 0 );
  objc_msgSend(v4, "sortUsingComparator:", &stru_100718EC0);
  return objc_autoreleaseReturnValue(v4);
}
