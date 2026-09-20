// -[DLWHTTP2Session initWithDelegate:queue:socket:] @ 0x1000fceb8 size=0x1f0
DLWHTTP2Session *__cdecl -[DLWHTTP2Session initWithDelegate:queue:socket:](
        DLWHTTP2Session *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x19
  id v9; // x20
  id v10; // x23
  void *v11; // x24
  void *v12; // x25
  void *v13; // x26
  void *v14; // x27
  DLWHTTP2Session *v15; // x21
  __int64 v16; // x1
  void *v17; // x22
  void *v18; // x22
  DLWChainSocket *v19; // x22
  DLWChainSocket *v20; // x22
  objc_super v22; // [xsp+0h] [xbp-60h] BYREF

  v8 = objc_retain(a4);
  v9 = objc_retain(a5);
  v10 = objc_retain(a3);
  v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "connectedAddress"));
  v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
  v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
  v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "uuid"));
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWHTTP2Session;
  v15 = -[DLWHTTPSession initWithDelegate:address:server:queue:sessionId:](
          &v22,
          "initWithDelegate:address:server:queue:sessionId:",
          v10,
          v11,
          v12,
          v8,
          v14);
  objc_release(v10);
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  if ( v15 )
  {
    -[DLWMuxSession setMaxReuseTimes:](v15, "setMaxReuseTimes:", arc4random_uniform(0x10u) + 16);
    v17 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableDictionary, v16);
    -[DLWHTTPSession setMap:](v15, "setMap:", v17);
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
    -[DLWHTTPSession setPadding:](v15, "setPadding:", objc_msgSend(v18, "padding"));
    objc_release(v18);
    -[DLWHTTP2Session setSocket:](v15, "setSocket:", v9);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](v15, "socket"));
    -[DLWChainSocket setDelegate:](v19, "setDelegate:", v15);
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2Session socket](v15, "socket"));
    -[DLWChainSocket setDelegateQueue:](v20, "setDelegateQueue:", v8);
    objc_release(v20);
    -[DLWHTTP2Session muxSessionDidHandshake](v15, "muxSessionDidHandshake");
  }
  objc_release(v9);
  objc_release(v8);
  return v15;
}