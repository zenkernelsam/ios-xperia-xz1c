// -[DLWHTTP2ProxyRequest applyScriptMessage:] @ 0x1000f8e5c
void __cdecl -[DLWHTTP2ProxyRequest applyScriptMessage:](DLWHTTP2ProxyRequest *self, SEL a2, id a3)
{
  id v4; // x19
  void *v5; // x0
  void *v6; // x21
  void *v7; // x22
  NSString *v8; // x23
  unsigned __int8 v9; // w24
  void *v10; // x22
  NSURL *v11; // x21
  NSString *v12; // x22
  NSString *v13; // x22
  NSString *v14; // x22
  NSNumber *v15; // x22
  NSString *v16; // x23
  NSNumber *v17; // x25
  NSString *v18; // x24
  NSString *v19; // x22
  NSString *v20; // x22
  NSString *v21; // x23
  NSString *v22; // x25
  NSString *v23; // x24
  void *v24; // x21
  void *v25; // x21
  void *v26; // x21
  void *v27; // x21
  NSString *v28; // x22

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "url"));
  if ( v5 )
  {
    v6 = v5;
    v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "url"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyRequest fullURL](self, "fullURL"));
    v9 = (unsigned __int8)objc_msgSend(v7, "isEqualToString:", v8);
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
    if ( (v9 & 1) == 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "url"));
      v11 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v10));
      objc_release(v10);
      if ( v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v11, "scheme"));
        objc_release(v12);
        if ( v12 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[NSURL scheme](v11, "scheme"));
          -[DLWHTTP2ProxyRequest setScheme:](self, "setScheme:", v13);
          objc_release(v13);
        }
        v14 = objc_retainAutoreleasedReturnValue(-[NSURL host](v11, "host"));
        objc_release(v14);
        if ( v14 )
        {
          v15 = objc_retainAutoreleasedReturnValue(-[NSURL port](v11, "port"));
          v16 = objc_retainAutoreleasedReturnValue(-[NSURL host](v11, "host"));
          if ( v15 )
          {
            v17 = objc_retainAutoreleasedReturnValue(-[NSURL port](v11, "port"));
            v18 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@:%@"), v16, v17));
            -[DLWHTTP2ProxyRequest setAuthority:](self, "setAuthority:", v18);
            objc_release(v18);
            objc_release(v17);
          }
          else
          {
            -[DLWHTTP2ProxyRequest setAuthority:](self, "setAuthority:", v16);
          }
          objc_release(v16);
          objc_release(v15);
        }
        v19 = objc_retainAutoreleasedReturnValue(-[NSURL path](v11, "path"));
        objc_release(v19);
        if ( v19 )
        {
          v20 = objc_retainAutoreleasedReturnValue(-[NSURL query](v11, "query"));
          v21 = objc_retainAutoreleasedReturnValue(-[NSURL path](v11, "path"));
          if ( v20 )
          {
            v22 = objc_retainAutoreleasedReturnValue(-[NSURL query](v11, "query"));
            v23 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@?%@"), v21, v22));
            -[DLWHTTP2ProxyRequest setPath:](self, "setPath:", v23);
            objc_release(v23);
            objc_release(v22);
          }
          else
          {
            -[DLWHTTP2ProxyRequest setPath:](self, "setPath:", v21);
          }
          objc_release(v21);
          objc_release(v20);
        }
      }
      objc_release(v11);
    }
  }
  v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "method"));
  objc_release(v24);
  if ( v24 )
  {
    v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "method"));
    -[DLWHTTP2ProxyRequest setMethod:](self, "setMethod:", v25);
    objc_release(v25);
  }
  v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "headersMap"));
  -[DLWHTTP2ProxyMessage setHeaders:](self, "setHeaders:", v26);
  objc_release(v26);
  v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "bodyData"));
  if ( objc_msgSend(v27, "length") )
  {
    if ( (unsigned int)objc_msgSend(v4, "requiresBody") )
    {
      v28 = objc_retainAutoreleasedReturnValue(
              +[NSString stringWithFormat:](
                &OBJC_CLASS___NSString,
                "stringWithFormat:",
                CFSTR("%lu"),
                objc_msgSend(v27, "length")));
      -[DLWHTTP2ProxyMessage setValue:forHTTPHeaderField:](
        self,
        "setValue:forHTTPHeaderField:",
        v28,
        CFSTR("content-length"));
      objc_release(v28);
    }
    -[DLWHTTP2ProxyMessage setBody:](self, "setBody:", v27);
  }
  objc_release(v27);
  objc_release(v4);
}
