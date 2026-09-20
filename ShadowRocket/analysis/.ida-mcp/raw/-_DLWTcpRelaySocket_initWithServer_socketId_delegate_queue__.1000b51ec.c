// -[DLWTcpRelaySocket initWithServer:socketId:delegate:queue:] @ 0x1000b51ec
DLWTcpRelaySocket *__cdecl -[DLWTcpRelaySocket initWithServer:socketId:delegate:queue:](
        DLWTcpRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        id a6)
{
  DLWTcpRelaySocket *v6; // x19
  DLWLogger *v7; // x20
  NSString *v8; // x21
  DLWServer *v9; // x22
  NSString *v10; // x23
  DLWServer *v11; // x24
  NSString *v12; // x25
  __int64 v13; // x1
  void *v14; // x20
  DLWServer *v15; // x21
  DLWBackend *v16; // x20
  DLWBackend *v17; // x20
  DLWBackend *v18; // x20
  DLWChainSocket *v19; // x20
  OS_dispatch_queue *v20; // x21
  OS_dispatch_queue *v21; // x22
  DLWChainSocket *v22; // x20
  DLWChainSocket *v23; // x20
  objc_super v25; // [xsp+20h] [xbp-50h] BYREF

  v25.receiver = self;
  v25.super_class = (Class)&OBJC_CLASS___DLWTcpRelaySocket;
  v6 = -[DLWRelaySocket initWithServer:socketId:delegate:queue:](
         &v25,
         "initWithServer:socketId:delegate:queue:",
         a3,
         a4,
         a5,
         a6);
  if ( v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](v6, "socketId"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](v6, "server"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v9, "host"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](v6, "server"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWServer port](v11, "port"));
      -[DLWLogger log:format:](v7, "log:format:", 3, CFSTR("relay socket <%@> init => %@:%@"), v8, v10, v12);
      objc_release(v12);
      objc_release(v11);
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
      objc_release(v7);
    }
    -[DLWRelaySocket setLastActive:](v6, "setLastActive:", CFAbsoluteTimeGetCurrent());
    v14 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableArray, v13);
    -[DLWTcpRelaySocket setPackets:](v6, "setPackets:", v14);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](v6, "server"));
    v16 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:group:delegate:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:group:delegate:",
              v15,
              0,
              v6));
    -[DLWTcpRelaySocket setBackend:](v6, "setBackend:", v16);
    objc_release(v16);
    objc_release(v15);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](v6, "backend"));
    -[DLWBackend setIsDatagram:](v17, "setIsDatagram:", 1);
    objc_release(v17);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](v6, "backend"));
    -[DLWTcpRelaySocket setRelaySegment:](
      v6,
      "setRelaySegment:",
      objc_opt_respondsToSelector(v18, "backendReadNextDatagram") & 1);
    objc_release(v18);
    v19 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](v6, "queue"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](v6, "queue"));
    v22 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
            v19,
            "initWithDelegate:delegateQueue:socketQueue:",
            v6,
            v20,
            v21);
    -[DLWTcpRelaySocket setSocket:](v6, "setSocket:", v22);
    objc_release(v22);
    objc_release(v21);
    objc_release(v20);
    v23 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](v6, "socket"));
    -[DLWChainSocket setIsDatagram:](v23, "setIsDatagram:", 1);
    objc_release(v23);
  }
  return v6;
}
