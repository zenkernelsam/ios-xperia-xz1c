// -[DLWHTTPSession initWithDelegate:address:server:queue:sessionId:] @ 0x1001babe4 size=0x298
DLWHTTPSession *__cdecl -[DLWHTTPSession initWithDelegate:address:server:queue:sessionId:](
        DLWHTTPSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  DLWHTTPSession *v13; // x20
  __int64 v14; // x1
  void *v15; // x21
  DLWServer *v16; // x21
  NSString *v17; // x22
  DLWServer *v18; // x23
  NSDictionary *v19; // x24
  id v20; // x25
  void *v21; // x21
  unsigned int v22; // w22
  void *v23; // x21
  unsigned int v24; // w22
  void *v25; // x21
  unsigned int v26; // w22
  objc_super v28; // [xsp+0h] [xbp-50h] BYREF

  v12 = objc_retain(a5);
  v28.receiver = self;
  v28.super_class = (Class)&OBJC_CLASS___DLWHTTPSession;
  v13 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v28,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          a4,
          v12,
          a6,
          a7);
  if ( v13 )
  {
    -[DLWMuxSession setMaxReuseTimes:](v13, "setMaxReuseTimes:", arc4random_uniform(0x10u) + 16);
    v15 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v14);
    -[DLWHTTPSession setMap:](v13, "setMap:", v15);
    objc_release(v15);
    -[DLWHTTPSession setPadding:](v13, "setPadding:", objc_msgSend(v12, "padding"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v13, "server"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v16, "obfs"));
    if ( -[NSString isEqualToString:](v17, "isEqualToString:", CFSTR("grpc")) )
    {
      -[DLWHTTPSession setGrpc:](v13, "setGrpc:", 1);
    }
    else
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v13, "server"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWServer pluginParam](v18, "pluginParam"));
      v20 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", CFSTR("mode")));
      -[DLWHTTPSession setGrpc:](v13, "setGrpc:", objc_msgSend(CFSTR("grpc"), "isEqualToString:", v20));
      objc_release(v20);
      objc_release(v19);
      objc_release(v18);
    }
    objc_release(v17);
    objc_release(v16);
    v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "type"));
    v22 = (unsigned int)objc_msgSend(v21, "isEqualToString:", CFSTR("HTTP2"));
    objc_release(v21);
    if ( v22 )
    {
      -[DLWHTTPSession setIsHTTP2:](v13, "setIsHTTP2:", 1);
    }
    else
    {
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "type"));
      v24 = (unsigned int)objc_msgSend(v23, "isEqualToString:", CFSTR("HTTP3"));
      objc_release(v23);
      if ( v24 )
      {
        -[DLWHTTPSession setIsHTTP3:](v13, "setIsHTTP3:", 1);
      }
      else
      {
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "type"));
        v26 = (unsigned int)objc_msgSend(v25, "isEqualToString:", CFSTR("TrustTunnel"));
        objc_release(v25);
        if ( v26 )
        {
          -[DLWHTTPSession setGrpc:](v13, "setGrpc:", 0);
          -[DLWHTTPSession setPadding:](v13, "setPadding:", 0);
          -[DLWHTTPSession setUdpStreamId:](v13, "setUdpStreamId:", 0xFFFFFFFFLL);
          -[DLWHTTPSession setIsTrustTunnel:](v13, "setIsTrustTunnel:", 1);
        }
      }
    }
  }
  objc_release(v12);
  return v13;
}