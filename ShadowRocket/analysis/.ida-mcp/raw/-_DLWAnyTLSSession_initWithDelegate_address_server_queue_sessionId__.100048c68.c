// -[DLWAnyTLSSession initWithDelegate:address:server:queue:sessionId:] @ 0x100048c68 size=0x1b4
DLWAnyTLSSession *__cdecl -[DLWAnyTLSSession initWithDelegate:address:server:queue:sessionId:](
        DLWAnyTLSSession *self,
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
  DLWAnyTLSSession *v15; // x0
  DLWAnyTLSSession *v16; // x22
  __int64 v17; // x1
  __int64 v18; // x0
  NSMutableArray *writeQueue; // x8
  void *v20; // x23
  DLWChainSocket *v21; // x23
  DLWChainSocket *v22; // x23
  DLWServer *v23; // x24
  objc_super v25; // [xsp+0h] [xbp-40h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v25.receiver = self;
  v25.super_class = (Class)&OBJC_CLASS___DLWAnyTLSSession;
  v15 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v25,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          v13,
          v14,
          a7);
  v16 = v15;
  if ( v15 )
  {
    -[DLWMuxSession setSkipIdleTimer:](v15, "setSkipIdleTimer:", 1);
    -[DLWMuxSession setCloseWait:](v16, "setCloseWait:", 1);
    v16->flags = 6;
    v18 = objc_opt_new(&OBJC_CLASS___NSMutableArray, v17);
    writeQueue = v16->writeQueue;
    v16->writeQueue = (NSMutableArray *)v18;
    objc_release(writeQueue);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "anytls_padding"));
    -[DLWAnyTLSSession setPadding:](v16, "setPadding:", v20);
    objc_release(v20);
    v21 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v16,
            v14,
            v14);
    -[DLWAnyTLSSession setRemote:](v16, "setRemote:", v21);
    objc_release(v21);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession remote](v16, "remote"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v16, "server"));
    -[DLWChainSocket connectToAddress:server:withTimeout:error:](
      v22,
      "connectToAddress:server:withTimeout:error:",
      v12,
      v23,
      0,
      -1.0);
    objc_release(v23);
    objc_release(v22);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v16;
}