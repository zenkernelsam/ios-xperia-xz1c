// -[DLWHTTP2ProxyRequest toHTTPMessage] @ 0x1000f949c
id __cdecl -[DLWHTTP2ProxyRequest toHTTPMessage](DLWHTTP2ProxyRequest *self, SEL a2)
{
  NSString *v3; // x0
  NSString *v4; // x21
  const __CFString *v5; // x22
  NSString *v6; // x0
  NSString *v7; // x23
  const __CFString *v8; // x3
  id v9; // x20
  NSArray *v10; // x21
  void *v11; // x0
  void *v12; // x23
  __int64 v13; // x27
  void *i; // x28
  void *v15; // x24
  void *v16; // x25
  unsigned __int8 v17; // w26
  void *v18; // x25
  void *v19; // x26
  void *v20; // x24
  NSString *v21; // x21
  NSUInteger v22; // x22
  NSString *v23; // x21
  NSData *v24; // x21
  NSUInteger v25; // x22
  NSData *v26; // x19
  __int128 v28; // [xsp+0h] [xbp-120h] BYREF
  __int128 v29; // [xsp+10h] [xbp-110h]
  __int128 v30; // [xsp+20h] [xbp-100h]
  __int128 v31; // [xsp+30h] [xbp-F0h]
  _BYTE v32[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest method](self, "method"));
  v4 = v3;
  if ( v3 )
    v5 = (const __CFString *)v3;
  else
    v5 = CFSTR("GET");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest path](self, "path"));
  v7 = v6;
  if ( v6 )
    v8 = (const __CFString *)v6;
  else
    v8 = CFSTR("/");
  v9 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTPMessage requestWithMethod:URL:version:](
           &OBJC_CLASS___DLWHTTPMessage,
           "requestWithMethod:URL:version:",
           v5,
           v8,
           CFSTR("HTTP/2")));
  objc_release(v7);
  objc_release(v4);
  v30 = 0u;
  v31 = 0u;
  v28 = 0u;
  v29 = 0u;
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage rawHeaders](self, "rawHeaders", 0));
  v11 = -[NSArray countByEnumeratingWithState:objects:count:](
          v10,
          "countByEnumeratingWithState:objects:count:",
          &v28,
          v32,
          16);
  if ( v11 )
  {
    v12 = v11;
    v13 = *(_QWORD *)v29;
    do
    {
      for ( i = 0; i != v12; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v29 != v13 )
          objc_enumerationMutation(v10);
        v15 = *(void **)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)i);
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "name"));
        v17 = (unsigned __int8)objc_msgSend(v16, "hasPrefix:", CFSTR(":"));
        objc_release(v16);
        if ( (v17 & 1) == 0 )
        {
          v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "name"));
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "capitalizedString"));
          v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "value"));
          objc_msgSend(v9, "addHeaderField:value:", v19, v20);
          objc_release(v20);
          objc_release(v19);
          objc_release(v18);
        }
      }
      v12 = -[NSArray countByEnumeratingWithState:objects:count:](
              v10,
              "countByEnumeratingWithState:objects:count:",
              &v28,
              v32,
              16);
    }
    while ( v12 );
  }
  objc_release(v10);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest authority](self, "authority"));
  v22 = -[NSString length](v21, "length");
  objc_release(v21);
  if ( v22 )
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest authority](self, "authority"));
    objc_msgSend(v9, "setHeaderField:value:", CFSTR("Host"), v23);
    objc_release(v23);
  }
  v24 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
  v25 = -[NSData length](v24, "length");
  objc_release(v24);
  if ( v25 )
  {
    v26 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
    objc_msgSend(v9, "setBody:", v26);
    objc_release(v26);
  }
  return objc_autoreleaseReturnValue(v9);
}
