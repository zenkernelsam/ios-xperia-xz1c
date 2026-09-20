// -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:] @ 0x100034790 size=0x394
id __cdecl -[DLWXHTTPSocket requestWithMethod:sessionId:sequence:body:grpcHeader:](
        DLWXHTTPSocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        bool a7)
{
  _BOOL4 v7; // w21
  id v11; // x23
  id v12; // x24
  id v13; // x25
  DLWXHTTPConfig *v14; // x22
  NSString *v15; // x26
  void *v16; // x19
  DLWXHTTPConfig *v17; // x26
  NSArray *v18; // x0
  NSArray *v19; // x27
  NSArray *v20; // x2
  NSMutableArray *v21; // x22
  DLWXHTTPConfig *v22; // x24
  NSString *v23; // x25
  NSUInteger v24; // x26
  DLWXHTTPConfig *v25; // x24
  NSString *v26; // x25
  NSString *v27; // x26
  id v28; // x23
  id v29; // x24
  DLWXHTTPConfig *v30; // x25
  unsigned __int8 v31; // w26
  __int64 v32; // x1
  id v33; // x25
  DLWXHTTPConfig *v34; // x21
  unsigned __int8 v35; // w25
  void *v36; // x20
  id v38; // [xsp+8h] [xbp-58h] BYREF

  v7 = a7;
  v11 = objc_retain(a6);
  v12 = objc_retain(a5);
  v13 = objc_retain(a4);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig path](v14, "path"));
  v16 = -[NSString mutableCopy](v15, "mutableCopy");
  objc_release(v15);
  objc_release(v14);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v18 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig headers](v17, "headers"));
  v19 = v18;
  if ( v18 )
    v20 = v18;
  else
    v20 = (NSArray *)__NSArray0__;
  v21 = objc_retainAutoreleasedReturnValue(+[NSMutableArray arrayWithArray:](&OBJC_CLASS___NSMutableArray, "arrayWithArray:", v20));
  objc_release(v19);
  objc_release(v17);
  -[DLWXHTTPSocket applyMetaWithSessionId:sequence:toPath:headers:](
    self,
    "applyMetaWithSessionId:sequence:toPath:headers:",
    v13,
    v12,
    v16,
    v21);
  objc_release(v12);
  objc_release(v13);
  v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v23 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig query](v22, "query"));
  v24 = -[NSString length](v23, "length");
  objc_release(v23);
  objc_release(v22);
  if ( v24 )
  {
    if ( (unsigned int)objc_msgSend(v16, "containsString:", CFSTR("?")) )
    {
      objc_msgSend(v16, "appendString:", CFSTR("&"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig query](v25, "query"));
      v27 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v26, "substringFromIndex:", 1));
      objc_msgSend(v16, "appendString:", v27);
      objc_release(v27);
    }
    else
    {
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig query](v25, "query"));
      objc_msgSend(v16, "appendString:", v26);
    }
    objc_release(v26);
    objc_release(v25);
  }
  v38 = v11;
  v28 = objc_retain(v11);
  -[DLWXHTTPSocket applyUplinkPayload:headers:path:bodyStorage:](
    self,
    "applyUplinkPayload:headers:path:bodyStorage:",
    v28,
    v21,
    v16,
    &v38);
  v29 = objc_retain(v38);
  objc_release(v28);
  -[DLWXHTTPSocket applyPaddingToPath:headers:](self, "applyPaddingToPath:headers:", v16, v21);
  -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](
    self,
    "addHeaderWithName:value:toHeaders:",
    CFSTR("accept-encoding"),
    CFSTR("identity"),
    v21);
  v30 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v31 = -[DLWXHTTPConfig hasUserAgent](v30, "hasUserAgent");
  objc_release(v30);
  if ( (v31 & 1) == 0 )
  {
    v33 = objc_retainAutoreleasedReturnValue(+[NSURLSession browserUserAgent](&OBJC_CLASS___NSURLSession, "browserUserAgent"));
    -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](
      self,
      "addHeaderWithName:value:toHeaders:",
      CFSTR("user-agent"),
      v33,
      v21);
    objc_release(v33);
  }
  if ( v7 )
  {
    v34 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
    v35 = -[DLWXHTTPConfig noGRPCHeader](v34, "noGRPCHeader");
    objc_release(v34);
    if ( (v35 & 1) == 0 )
      -[DLWXHTTPSocket addHeaderWithName:value:toHeaders:](
        self,
        "addHeaderWithName:value:toHeaders:",
        CFSTR("content-type"),
        CFSTR("application/grpc"),
        v21);
  }
  v36 = (void *)objc_opt_new(&OBJC_CLASS___DLWXHTTPRequest, v32);
  objc_msgSend(v36, "setPath:", v16);
  objc_msgSend(v36, "setHeaders:", v21);
  objc_msgSend(v36, "setBody:", v29);
  objc_release(v29);
  objc_release(v21);
  objc_release(v16);
  objc_release(v28);
  return objc_autoreleaseReturnValue(v36);
}