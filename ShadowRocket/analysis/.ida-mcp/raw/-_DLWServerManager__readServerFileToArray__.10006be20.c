// -[DLWServerManager _readServerFileToArray:] @ 0x10006be20
void __cdecl -[DLWServerManager _readServerFileToArray:](DLWServerManager *self, SEL a2, id a3)
{
  id v4; // x21
  id v5; // x23
  NSFileManager *v6; // x24
  NSString *v7; // x22
  void *v8; // x20
  __int64 v9; // x1
  void *v10; // x22
  id v11; // x21
  void *v12; // x23
  __int64 v13; // x25
  void *i; // x19
  void *v15; // x24
  void *v16; // x24
  id v17; // x23
  void *v18; // x24
  __int64 v19; // x28
  void *j; // x19
  void *v21; // x25
  void *v22; // x26
  unsigned int v23; // w27
  id v24; // x23
  void *v25; // x24
  __int64 v26; // x28
  void *k; // x19
  void *v28; // x25
  void *v29; // x26
  unsigned __int8 v30; // w27
  NSString *v31; // [xsp+8h] [xbp-2A8h]
  __int128 v32; // [xsp+10h] [xbp-2A0h] BYREF
  __int128 v33; // [xsp+20h] [xbp-290h]
  __int128 v34; // [xsp+30h] [xbp-280h]
  __int128 v35; // [xsp+40h] [xbp-270h]
  __int128 v36; // [xsp+50h] [xbp-260h] BYREF
  __int128 v37; // [xsp+60h] [xbp-250h]
  __int128 v38; // [xsp+70h] [xbp-240h]
  __int128 v39; // [xsp+80h] [xbp-230h]
  __int128 v40; // [xsp+90h] [xbp-220h] BYREF
  __int128 v41; // [xsp+A0h] [xbp-210h]
  __int128 v42; // [xsp+B0h] [xbp-200h]
  __int128 v43; // [xsp+C0h] [xbp-1F0h]
  _BYTE v44[128]; // [xsp+D0h] [xbp-1E0h] BYREF
  _BYTE v45[128]; // [xsp+150h] [xbp-160h] BYREF
  _BYTE v46[128]; // [xsp+1D0h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v31 = objc_retainAutoreleasedReturnValue(-[DLWServerManager resourcePath](self, "resourcePath"));
  v5 = objc_retainAutoreleasedReturnValue(
         +[NSKeyedUnarchiver safe_unarchiveObjectWithFile:objectClass:](
           &OBJC_CLASS___NSKeyedUnarchiver,
           "safe_unarchiveObjectWithFile:objectClass:",
           v31,
           objc_opt_class(&OBJC_CLASS___DLWServer)));
  v6 = objc_retainAutoreleasedReturnValue(+[NSFileManager defaultManager](&OBJC_CLASS___NSFileManager, "defaultManager"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWServerManager metaPath](self, "metaPath"));
  -[NSFileManager removeItemAtPath:error:](v6, "removeItemAtPath:error:", v7, 0);
  objc_release(v7);
  objc_release(v6);
  v8 = v5;
  v10 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v9);
  v40 = 0u;
  v41 = 0u;
  v42 = 0u;
  v43 = 0u;
  v11 = objc_retain(v4);
  v12 = objc_msgSend(v11, "countByEnumeratingWithState:objects:count:", &v40, v46, 16);
  if ( v12 )
  {
    v13 = *(_QWORD *)v41;
    do
    {
      for ( i = 0; i != v12; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v41 != v13 )
          objc_enumerationMutation(v11);
        v15 = *(void **)(*((_QWORD *)&v40 + 1) + 8LL * (_QWORD)i);
        if ( (unsigned int)objc_msgSend(v15, "fails") )
        {
          v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "uuid"));
          objc_msgSend(v10, "addObject:", v16);
          objc_release(v16);
        }
      }
      v12 = objc_msgSend(v11, "countByEnumeratingWithState:objects:count:", &v40, v46, 16);
    }
    while ( v12 );
  }
  objc_release(v11);
  if ( objc_msgSend(v10, "count") && v8 && objc_msgSend(v8, "count") )
  {
    v38 = 0u;
    v39 = 0u;
    v36 = 0u;
    v37 = 0u;
    v17 = objc_retain(v8);
    v18 = objc_msgSend(v17, "countByEnumeratingWithState:objects:count:", &v36, v45, 16);
    if ( v18 )
    {
      v19 = *(_QWORD *)v37;
      do
      {
        for ( j = 0; j != v18; j = (char *)j + 1 )
        {
          if ( *(_QWORD *)v37 != v19 )
            objc_enumerationMutation(v17);
          v21 = *(void **)(*((_QWORD *)&v36 + 1) + 8LL * (_QWORD)j);
          v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "uuid"));
          v23 = (unsigned int)objc_msgSend(v10, "containsObject:", v22);
          objc_release(v22);
          if ( v23 )
            objc_msgSend(v21, "setFails:", 1);
        }
        v18 = objc_msgSend(v17, "countByEnumeratingWithState:objects:count:", &v36, v45, 16);
      }
      while ( v18 );
    }
    objc_release(v17);
  }
  objc_msgSend(v11, "removeAllObjects");
  if ( objc_msgSend(v8, "count") )
  {
    v34 = 0u;
    v35 = 0u;
    v32 = 0u;
    v33 = 0u;
    v24 = objc_retain(v8);
    v25 = objc_msgSend(v24, "countByEnumeratingWithState:objects:count:", &v32, v44, 16);
    if ( !v25 )
      goto LABEL_35;
    v26 = *(_QWORD *)v33;
    while ( 1 )
    {
      for ( k = 0; k != v25; k = (char *)k + 1 )
      {
        if ( *(_QWORD *)v33 != v26 )
          objc_enumerationMutation(v24);
        v28 = *(void **)(*((_QWORD *)&v32 + 1) + 8LL * (_QWORD)k);
        v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v28, "host"));
        if ( objc_msgSend(v29, "length") )
        {
          objc_release(v29);
        }
        else
        {
          v30 = (unsigned __int8)objc_msgSend(v28, "isSubscribe");
          objc_release(v29);
          if ( (v30 & 1) != 0 )
            continue;
        }
        objc_msgSend(v11, "addObject:", v28);
      }
      v25 = objc_msgSend(v24, "countByEnumeratingWithState:objects:count:", &v32, v44, 16);
      if ( !v25 )
      {
LABEL_35:
        objc_release(v24);
        break;
      }
    }
  }
  objc_release(v10);
  objc_release(v31);
  objc_release(v8);
  objc_release(v11);
}
