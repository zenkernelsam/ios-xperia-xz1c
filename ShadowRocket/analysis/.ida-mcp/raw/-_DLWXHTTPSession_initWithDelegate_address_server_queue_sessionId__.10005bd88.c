// -[DLWXHTTPSession initWithDelegate:address:server:queue:sessionId:] @ 0x10005bd88 size=0x1e8
DLWXHTTPSession *__cdecl -[DLWXHTTPSession initWithDelegate:address:server:queue:sessionId:](
        DLWXHTTPSession *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  __int64 v13; // x1
  DLWXHTTPSession *v14; // x20
  void *v15; // x21
  DLWXHTTPConfig *v16; // x21
  DLWXHTTPConfig *v17; // x21
  unsigned int v18; // w22
  __int64 v19; // x1
  void *v20; // x21
  DLWLogger *v21; // x21
  DLWXHTTPConfig *v22; // x22
  void *v23; // x23
  DLWXHTTPConfig *v24; // x24
  NSString *v25; // x25
  objc_super v27; // [xsp+10h] [xbp-50h] BYREF

  v12 = objc_retain(a5);
  v27.receiver = self;
  v27.super_class = (Class)&OBJC_CLASS___DLWXHTTPSession;
  v14 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v27,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          a4,
          v12,
          a6,
          a7);
  if ( v14 )
  {
    v15 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v13);
    -[DLWXHTTPSession setMap:](v14, "setMap:", v15);
    objc_release(v15);
    v16 = -[DLWXHTTPConfig initWithServer:](objc_alloc(&OBJC_CLASS___DLWXHTTPConfig), "initWithServer:", v12);
    -[DLWXHTTPSession setConfig:](v14, "setConfig:", v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](v14, "config"));
    v18 = -[DLWXHTTPConfig httpVersion](v17, "httpVersion");
    objc_release(v17);
    if ( v18 >= 2 )
    {
      v20 = (void *)objc_opt_new(&OBJC_CLASS___GCDLinkedMap, v19);
      -[DLWXHTTPSession setLmap:](v14, "setLmap:", v20);
      objc_release(v20);
    }
    -[DLWXHTTPSession resolveDownloadAddressIfNeeded](v14, "resolveDownloadAddressIfNeeded");
    if ( byte_100804E10 == 1 )
    {
      v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](v14, "config"));
      v23 = (void *)-[DLWXHTTPConfig httpVersion](v22, "httpVersion");
      v24 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSession config](v14, "config"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPConfig modeString](v24, "modeString"));
      -[DLWLogger log:format:](v21, "log:format:", 3, CFSTR("xhttp http %u session mode => %@"), v23, v25);
      objc_release(v25);
      objc_release(v24);
      objc_release(v22);
      objc_release(v21);
    }
  }
  objc_release(v12);
  return v14;
}