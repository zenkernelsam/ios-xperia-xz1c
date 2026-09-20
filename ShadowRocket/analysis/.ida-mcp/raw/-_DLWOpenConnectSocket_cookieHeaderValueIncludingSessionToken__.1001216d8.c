// -[DLWOpenConnectSocket cookieHeaderValueIncludingSessionToken:] @ 0x1001216d8 size=0x250
id __cdecl -[DLWOpenConnectSocket cookieHeaderValueIncludingSessionToken:](DLWOpenConnectSocket *self, SEL a2, bool a3)
{
  _BOOL4 v3; // w20
  NSMutableDictionary *v5; // x22
  void *v6; // x19
  NSString *v7; // x20
  void *v8; // x22
  void *v9; // x20
  id v10; // x21
  void *v11; // x0
  void *v12; // x22
  __int64 v13; // x26
  void *i; // x28
  __int64 v15; // x25
  void *v16; // x24
  NSString *v17; // x25
  void *v18; // x21
  __int128 v20; // [xsp+10h] [xbp-120h] BYREF
  __int128 v21; // [xsp+20h] [xbp-110h]
  __int128 v22; // [xsp+30h] [xbp-100h]
  __int128 v23; // [xsp+40h] [xbp-F0h]
  _BYTE v24[128]; // [xsp+50h] [xbp-E0h] BYREF

  v3 = a3;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authCookies](self, "authCookies"));
  v6 = -[NSMutableDictionary mutableCopy](v5, "mutableCopy");
  objc_release(v5);
  if ( v3 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket sessionToken](self, "sessionToken"));
    if ( -[NSString length](v7, "length") )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", CFSTR("webvpn")));
      objc_release(v8);
      objc_release(v7);
      if ( v8 )
        goto LABEL_6;
      v7 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket sessionToken](self, "sessionToken"));
      objc_msgSend(v6, "setObject:forKeyedSubscript:", v7, CFSTR("webvpn"));
    }
    objc_release(v7);
  }
LABEL_6:
  v9 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
  v20 = 0u;
  v21 = 0u;
  v22 = 0u;
  v23 = 0u;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket supportedAuthCookieNames](self, "supportedAuthCookieNames"));
  v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
  if ( v11 )
  {
    v12 = v11;
    v13 = *(_QWORD *)v21;
    do
    {
      for ( i = 0; i != v12; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v21 != v13 )
          objc_enumerationMutation(v10);
        v15 = *(_QWORD *)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)i);
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v15));
        if ( objc_msgSend(v16, "length") )
        {
          v17 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@=%@"), v15, v16));
          objc_msgSend(v9, "addObject:", v17);
          objc_release(v17);
        }
        objc_release(v16);
      }
      v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
    }
    while ( v12 );
  }
  objc_release(v10);
  v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "componentsJoinedByString:", CFSTR("; ")));
  objc_release(v9);
  objc_release(v6);
  return objc_autoreleaseReturnValue(v18);
}