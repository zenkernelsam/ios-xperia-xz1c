// -[DLWServerManager serverNamesWithRegex:sorted:] @ 0x1000733c0
id __cdecl -[DLWServerManager serverNamesWithRegex:sorted:](DLWServerManager *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  id v6; // x21
  __int64 v7; // x1
  void *v8; // x20
  id v9; // x21
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x27
  void *i; // x22
  void *v14; // x24
  void *v15; // x26
  void *v16; // x25
  void *v17; // x26
  void *v18; // x25
  _BOOL4 v20; // [xsp+4h] [xbp-14Ch]
  _QWORD v21[4]; // [xsp+8h] [xbp-148h] BYREF
  id v22; // [xsp+28h] [xbp-128h]
  __int128 v23; // [xsp+30h] [xbp-120h] BYREF
  __int128 v24; // [xsp+40h] [xbp-110h]
  __int128 v25; // [xsp+50h] [xbp-100h]
  __int128 v26; // [xsp+60h] [xbp-F0h]
  _BYTE v27[128]; // [xsp+70h] [xbp-E0h] BYREF

  v20 = a4;
  v5 = objc_retain(a3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServerManager all](self, "all"));
  v8 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v7);
  v23 = 0u;
  v24 = 0u;
  v25 = 0u;
  v26 = 0u;
  v9 = objc_retain(v6);
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v23, v27, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v24;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v24 != v12 )
          objc_enumerationMutation(v9);
        v14 = *(void **)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)i);
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "title"));
        v16 = objc_msgSend(v15, "length");
        objc_release(v15);
        if ( v16 )
        {
          if ( ((unsigned int)objc_msgSend(v14, "isSubscribe") & 1) == 0 )
          {
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "title"));
            v18 = objc_msgSend(v5, "rangeOfFirstMatchInString:options:range:", v17, 0, 0, v16);
            objc_release(v17);
            if ( v18 != (void *)0x7FFFFFFFFFFFFFFFLL )
              objc_msgSend(v8, "addObject:", v14);
          }
        }
      }
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v23, v27, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
  if ( objc_msgSend(v8, "count") )
  {
    if ( v20 )
      objc_msgSend(v8, "serversSortByPing");
    v21[0] = _NSConcreteStackBlock;
    v21[1] = 3254779904LL;
    v21[2] = sub_1000735EC;
    v21[3] = &unk_100719EF8;
    v22 = objc_retain(v8);
    objc_msgSend(v22, "enumerateObjectsUsingBlock:", v21);
    objc_release(v22);
  }
  objc_release(v9);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
