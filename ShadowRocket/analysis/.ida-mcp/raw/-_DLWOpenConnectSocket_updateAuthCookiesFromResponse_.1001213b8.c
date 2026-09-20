// -[DLWOpenConnectSocket updateAuthCookiesFromResponse] @ 0x1001213b8
void __cdecl -[DLWOpenConnectSocket updateAuthCookiesFromResponse](DLWOpenConnectSocket *self, SEL a2)
{
  DLWHTTPMessage *v3; // x19
  id v4; // x21
  id v5; // x20
  NSCharacterSet *v6; // x22
  id v7; // x21
  __int64 v8; // x23
  const __CFString *v9; // x25
  void *v10; // x24
  void *v11; // x19
  void *v12; // x20
  void *v13; // x27
  char *v14; // x0
  char *v15; // x19
  void *v16; // x20
  void *v17; // x28
  __int64 v18; // x26
  const __CFString *v19; // x23
  id v20; // x25
  void *v21; // x20
  void *v22; // x19
  void *v23; // x21
  NSMutableDictionary *v24; // x0
  NSMutableDictionary *v25; // x20
  void *v26; // [xsp+0h] [xbp-140h]
  DLWOpenConnectSocket *v27; // [xsp+8h] [xbp-138h]
  NSSet *v28; // [xsp+10h] [xbp-130h]
  void *v29; // [xsp+18h] [xbp-128h]
  __int128 v30; // [xsp+20h] [xbp-120h] BYREF
  __int128 v31; // [xsp+30h] [xbp-110h]
  __int128 v32; // [xsp+40h] [xbp-100h]
  __int128 v33; // [xsp+50h] [xbp-F0h]
  _BYTE v34[128]; // [xsp+60h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket httpResponse](self, "httpResponse"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTPMessage valuesForHeaderField:](v3, "valuesForHeaderField:", CFSTR("Set-Cookie")));
  objc_release(v3);
  if ( objc_msgSend(v4, "count") )
  {
    v27 = self;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket supportedAuthCookieNames](self, "supportedAuthCookieNames"));
    v28 = objc_retainAutoreleasedReturnValue(+[NSSet setWithArray:](&OBJC_CLASS___NSSet, "setWithArray:", v5));
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(
           +[NSCharacterSet whitespaceAndNewlineCharacterSet](
             &OBJC_CLASS___NSCharacterSet,
             "whitespaceAndNewlineCharacterSet"));
    v30 = 0u;
    v31 = 0u;
    v32 = 0u;
    v33 = 0u;
    v26 = v4;
    v7 = objc_retain(v4);
    v29 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v30, v34, 16);
    if ( v29 )
    {
      v8 = *(_QWORD *)v31;
      v9 = CFSTR(";");
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v31 != v8 )
            objc_enumerationMutation(v7);
          v11 = objc_retainAutoreleasedReturnValue(
                  objc_msgSend(
                    *(id *)(*((_QWORD *)&v30 + 1) + 8LL * (_QWORD)v10),
                    "componentsSeparatedByString:",
                    v9,
                    v26));
          v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "firstObject"));
          v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "stringByTrimmingCharactersInSet:", v6));
          objc_release(v12);
          objc_release(v11);
          v14 = (char *)objc_msgSend(v13, "rangeOfString:", CFSTR("="));
          if ( v14 != (char *)0x7FFFFFFFFFFFFFFFLL )
          {
            v15 = v14;
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "substringToIndex:", v14));
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "stringByTrimmingCharactersInSet:", v6));
            objc_release(v16);
            if ( -[NSSet containsObject:](v28, "containsObject:", v17) )
            {
              v18 = v8;
              v19 = v9;
              v20 = v7;
              v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "substringFromIndex:", v15 + 1));
              v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v21, "stringByTrimmingCharactersInSet:", v6));
              objc_release(v21);
              v23 = objc_msgSend(v22, "length");
              v24 = objc_retainAutoreleasedReturnValue(-[DLWOpenConnectSocket authCookies](v27, "authCookies"));
              v25 = v24;
              if ( v23 )
                -[NSMutableDictionary setObject:forKeyedSubscript:](v24, "setObject:forKeyedSubscript:", v22, v17);
              else
                -[NSMutableDictionary removeObjectForKey:](v24, "removeObjectForKey:", v17);
              objc_release(v25);
              objc_release(v22);
              v7 = v20;
              v9 = v19;
              v8 = v18;
            }
            objc_release(v17);
          }
          objc_release(v13);
          v10 = (char *)v10 + 1;
        }
        while ( v29 != v10 );
        v29 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v30, v34, 16);
      }
      while ( v29 );
    }
    objc_release(v7);
    objc_release(v6);
    objc_release(v28);
    v4 = v26;
  }
  objc_release(v4);
}
