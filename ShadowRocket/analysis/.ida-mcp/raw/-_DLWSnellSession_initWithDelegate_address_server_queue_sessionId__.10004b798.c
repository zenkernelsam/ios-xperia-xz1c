// -[DLWSnellSession initWithDelegate:address:server:queue:sessionId:] @ 0x10004b798 size=0x1ec
DLWSnellSession *__cdecl -[DLWSnellSession initWithDelegate:address:server:queue:sessionId:](
        DLWSnellSession *self,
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
  DLWSnellSession *v15; // x0
  DLWSnellSession *v16; // x22
  void *v17; // x23
  id v18; // x23
  DLWSnellBackend *v19; // x23
  void *v20; // x24
  DLWChainSocket *v21; // x23
  DLWChainSocket *v22; // x23
  objc_super v24; // [xsp+0h] [xbp-40h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v24.receiver = self;
  v24.super_class = (Class)&OBJC_CLASS___DLWSnellSession;
  v15 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v24,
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
    v17 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    -[DLWSnellSession setWriteQueue:](v16, "setWriteQueue:", v17);
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(
            +[DLWSnellBackend sessionWithServer:delegate:](
              &OBJC_CLASS___DLWSnellBackend,
              "sessionWithServer:delegate:",
              v13,
              v16));
    -[DLWSnellSession setBackend:](v16, "setBackend:", v18);
    objc_release(v18);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession backend](v16, "backend"));
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "host"));
    -[DLWSnellBackend backendConnectWithHost:onPort:isConnect:](
      v19,
      "backendConnectWithHost:onPort:isConnect:",
      v20,
      objc_msgSend(v13, "finalPort"),
      1);
    objc_release(v20);
    objc_release(v19);
    v21 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v16,
            v14,
            v14);
    -[DLWSnellSession setRemote:](v16, "setRemote:", v21);
    objc_release(v21);
    v22 = objc_retainAutoreleasedReturnValue(-[DLWSnellSession remote](v16, "remote"));
    -[DLWChainSocket connectToAddress:server:withTimeout:error:](
      v22,
      "connectToAddress:server:withTimeout:error:",
      v12,
      v13,
      0,
      -1.0);
    objc_release(v22);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v16;
}