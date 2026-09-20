// -[DLWHTTP2ProxyResponse toHTTPMessage] @ 0x1000f9990
id __cdecl -[DLWHTTP2ProxyResponse toHTTPMessage](DLWHTTP2ProxyResponse *self, SEL a2)
{
  __int64 v3; // x21
  NSString *v4; // x22
  id v5; // x20
  NSArray *v6; // x21
  NSUInteger v7; // x22
  NSArray *v8; // x21
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x27
  void *i; // x28
  void *v13; // x24
  void *v14; // x25
  unsigned __int8 v15; // w26
  void *v16; // x25
  void *v17; // x26
  void *v18; // x24
  id v19; // x0
  NSDictionary *v20; // x21
  NSData *v21; // x21
  NSUInteger v22; // x22
  NSData *v23; // x19
  _QWORD v25[4]; // [xsp+8h] [xbp-148h] BYREF
  id v26; // [xsp+28h] [xbp-128h]
  __int128 v27; // [xsp+30h] [xbp-120h] BYREF
  __int128 v28; // [xsp+40h] [xbp-110h]
  __int128 v29; // [xsp+50h] [xbp-100h]
  __int128 v30; // [xsp+60h] [xbp-F0h]
  _BYTE v31[128]; // [xsp+70h] [xbp-E0h] BYREF

  v3 = -[DLWHTTP2ProxyResponse statusCode](self, "statusCode");
  v4 = objc_retainAutoreleasedReturnValue(
         +[NSString stringWithFormat:](
           &OBJC_CLASS___NSString,
           "stringWithFormat:",
           CFSTR("%d"),
           -[DLWHTTP2ProxyResponse statusCode](self, "statusCode")));
  v5 = objc_retainAutoreleasedReturnValue(
         +[DLWHTTPMessage responseWithStatusCode:statusLine:version:](
           &OBJC_CLASS___DLWHTTPMessage,
           "responseWithStatusCode:statusLine:version:",
           v3,
           v4,
           CFSTR("HTTP/2")));
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage rawHeaders](self, "rawHeaders"));
  v7 = -[NSArray count](v6, "count");
  objc_release(v6);
  if ( v7 )
  {
    v29 = 0u;
    v30 = 0u;
    v27 = 0u;
    v28 = 0u;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage rawHeaders](self, "rawHeaders"));
    v9 = -[NSArray countByEnumeratingWithState:objects:count:](
           v8,
           "countByEnumeratingWithState:objects:count:",
           &v27,
           v31,
           16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v28;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v28 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
          v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
          v15 = (unsigned __int8)objc_msgSend(v14, "hasPrefix:", CFSTR(":"));
          objc_release(v14);
          if ( (v15 & 1) == 0 )
          {
            v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "name"));
            v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "capitalizedString"));
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "value"));
            objc_msgSend(v5, "addHeaderField:value:", v17, v18);
            objc_release(v18);
            objc_release(v17);
            objc_release(v16);
          }
        }
        v10 = -[NSArray countByEnumeratingWithState:objects:count:](
                v8,
                "countByEnumeratingWithState:objects:count:",
                &v27,
                v31,
                16);
      }
      while ( v10 );
    }
    v19 = v8;
  }
  else
  {
    v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage headers](self, "headers"));
    v25[0] = _NSConcreteStackBlock;
    v25[1] = 3254779904LL;
    v25[2] = sub_1000F9C78;
    v25[3] = &unk_100718398;
    v26 = objc_retain(v5);
    -[NSDictionary enumerateKeysAndObjectsUsingBlock:](v20, "enumerateKeysAndObjectsUsingBlock:", v25);
    objc_release(v20);
    v19 = v26;
  }
  objc_release(v19);
  v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
  v22 = -[NSData length](v21, "length");
  objc_release(v21);
  if ( v22 )
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyMessage body](self, "body"));
    objc_msgSend(v5, "setBody:", v23);
    objc_release(v23);
  }
  return objc_autoreleaseReturnValue(v5);
}
