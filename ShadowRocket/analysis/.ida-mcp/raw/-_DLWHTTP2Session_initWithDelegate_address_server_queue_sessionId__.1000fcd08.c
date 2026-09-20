// -[DLWHTTP2Session initWithDelegate:address:server:queue:sessionId:] @ 0x1000fcd08 size=0x1b0
DLWHTTP2Session *__cdecl -[DLWHTTP2Session initWithDelegate:address:server:queue:sessionId:](
        DLWHTTP2Session *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x19
  id v13; // x20
  id v14; // x21
  DLWHTTP2Session *v15; // x22
  DLWChainSocket *v16; // x23
  void *v17; // x23
  void *v18; // x24
  void *v19; // x25
  DLWChainSocket *v20; // x26
  DLWChainSocket *v21; // x23
  DLWServer *v22; // x24
  objc_super v24; // [xsp+0h] [xbp-50h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v24.receiver = self;
  v24.super_class = (Class)&OBJC_CLASS___DLWHTTP2Session;
  v15 = -[DLWHTTPSession initWithDelegate:address:server:queue:sessionId:](
          &v24,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          v13,
          v14,
          a7);
  if ( v15 )
  {
    v16 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v15,
            v14,
            v14);
    -[DLWHTTP2Session setSocket:](v15, "setSocket:", v16);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "pluginParam"));
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "objectForKeyedSubscript:", CFSTR("tfo")));
    v19 = objc_msgSend(v18, "boolValue");
    v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](v15, "socket"));
    -[DLWChainSocket setFastOpenEnabled:](v20, "setFastOpenEnabled:", v19);
    objc_release(v20);
    objc_release(v18);
    objc_release(v17);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](v15, "socket"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
    -[DLWChainSocket connectToAddress:server:withTimeout:error:](
      v21,
      "connectToAddress:server:withTimeout:error:",
      v12,
      v22,
      0,
      5.0);
    objc_release(v22);
    objc_release(v21);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v15;
}