// -[DLWCloakSession initWithDelegate:address:server:queue:sessionId:] @ 0x100175af0 size=0x190
DLWCloakSession *__cdecl -[DLWCloakSession initWithDelegate:address:server:queue:sessionId:](
        DLWCloakSession *self,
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
  DLWCloakSession *v15; // x22
  DLWCloakObfs *v16; // x23
  void *v17; // x24
  DLWCloakObfs *v18; // x23
  DLWChainSocket *v19; // x23
  DLWChainSocket *v20; // x23
  DLWServer *v21; // x24
  objc_super v23; // [xsp+0h] [xbp-40h] BYREF

  v12 = objc_retain(a4);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v23.receiver = self;
  v23.super_class = (Class)&OBJC_CLASS___DLWCloakSession;
  v15 = -[DLWMuxSession initWithDelegate:address:server:queue:sessionId:](
          &v23,
          "initWithDelegate:address:server:queue:sessionId:",
          a3,
          v12,
          v13,
          v14,
          a7);
  if ( v15 )
  {
    v16 = objc_alloc(&OBJC_CLASS___DLWCloakObfs);
    v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v13, "pluginParam"));
    v18 = -[DLWCloakObfs initWithOptions:](v16, "initWithOptions:", v17);
    -[DLWCloakSession setObfs:](v15, "setObfs:", v18);
    objc_release(v18);
    objc_release(v17);
    v19 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            objc_alloc(&OBJC_CLASS___DLWChainSocket),
            "initWithDelegate:delegateQueue:socketQueue:",
            v15,
            v14,
            v14);
    -[DLWCloakSession setSocket:](v15, "setSocket:", v19);
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWCloakSession socket](v15, "socket"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession server](v15, "server"));
    -[DLWChainSocket connectToAddress:server:withTimeout:error:](
      v20,
      "connectToAddress:server:withTimeout:error:",
      v12,
      v21,
      0,
      5.0);
    objc_release(v21);
    objc_release(v20);
  }
  objc_release(v14);
  objc_release(v13);
  objc_release(v12);
  return v15;
}