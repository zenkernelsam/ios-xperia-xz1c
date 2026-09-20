// -[DLWTcpRelaySocket connectToHost:port:server:] @ 0x1000b57f8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpRelaySocket connectToHost:port:server:](
        DLWTcpRelaySocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v5; // x21
  id v8; // x19
  id v9; // x22
  DLWBackend *v10; // x23
  DLWBackend *v11; // x21
  DLWLogger *v12; // x21
  NSString *v13; // x22
  void *v14; // x23
  DLWUdpSocket *v15; // x22
  DLWChainSocket *v16; // x21
  OS_dispatch_queue *v17; // x23
  DLWUdpSocket *v18; // x22
  void *v19; // x21

  v5 = a4;
  v8 = objc_retain(a5);
  v9 = objc_retain(a3);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  -[DLWBackend backendConnectWithHost:onPort:isConnect:](v10, "backendConnectWithHost:onPort:isConnect:", v9, v5, 1);
  objc_release(v9);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  LODWORD(v9) = -[DLWBackend usesUDPTransport](v11, "usesUDPTransport");
  objc_release(v11);
  if ( (_DWORD)v9 )
  {
    if ( byte_100804E10 == 1 )
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "finalHost"));
      -[DLWLogger log:format:](
        v12,
        "log:format:",
        3,
        CFSTR("relay socket <%@> connect udp proxy => %@:%hu"),
        v13,
        v14,
        objc_msgSend(v8, "finalPort"));
      objc_release(v14);
      objc_release(v13);
      objc_release(v12);
    }
    v15 = objc_alloc(&OBJC_CLASS___DLWUdpSocket);
    v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "finalHost"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    v18 = -[DLWUdpSocket initWithSocketId:delegate:queue:](v15, "initWithSocketId:delegate:queue:", v16, self, v17);
    -[DLWTcpRelaySocket setUdpSocket:](self, "setUdpSocket:", v18);
    objc_release(v18);
    objc_release(v17);
  }
  else
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWChainSocket setServer:](v16, "setServer:", v8);
  }
  objc_release(v16);
  v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "finalHost"));
  -[DLWRelaySocket lookupHost:port:](self, "lookupHost:port:", v19, objc_msgSend(v8, "finalPort"));
  objc_release(v19);
  objc_release(v8);
}
