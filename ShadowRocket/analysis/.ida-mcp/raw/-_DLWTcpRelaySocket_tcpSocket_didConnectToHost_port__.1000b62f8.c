// -[DLWTcpRelaySocket tcpSocket:didConnectToHost:port:] @ 0x1000b62f8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpRelaySocket tcpSocket:didConnectToHost:port:](
        DLWTcpRelaySocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  __int64 v5; // x22
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x23
  NSString *v11; // x24
  DLWBackend *v12; // x22
  DLWBackend *v13; // x23
  unsigned int v14; // w24
  DLWLogger *v15; // x22
  NSString *v16; // x23
  DLWBackend *v17; // x24
  DLWServer *v18; // x25
  id v19; // x26
  DLWChainSocket *v20; // x21
  DLWBackend *v21; // x22
  DLWRelaySocketDelegate *v22; // x23
  DLWServer *v23; // x22
  void *v24; // x22
  NSMutableArray *v25; // x22
  void *v26; // x23
  DLWUdpSocket *v27; // x22

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  if ( byte_100804E10 == 1 )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
    -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("relay socket <%@> connect to host => %@:%hu"), v11, v9, v5);
    objc_release(v11);
    objc_release(v10);
  }
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  if ( v12 && ((unsigned int)objc_msgSend(v8, "supportsHTTP2") & 1) != 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    v14 = -[DLWBackend canSwitchToHTTP2](v13, "canSwitchToHTTP2");
    objc_release(v13);
    objc_release(v12);
    if ( v14 )
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
        v18 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v17, "server"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v18, "localizedDescription"));
        -[DLWLogger log:format:](v15, "log:format:", 3, CFSTR("relay socket <%@> switch to http2 => %@"), v16, v19);
        objc_release(v19);
        objc_release(v18);
        objc_release(v17);
        objc_release(v16);
        objc_release(v15);
      }
      v20 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
      -[DLWChainSocket switchToHTTP2](v20, "switchToHTTP2");
      objc_release(v20);
      goto LABEL_17;
    }
  }
  else
  {
    objc_release(v12);
  }
  v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  if ( ((unsigned int)-[DLWBackend backendHandshake](v21, "backendHandshake") & 1) != 0 )
  {
    v22 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
    objc_release(v22);
    objc_release(v21);
    if ( v22 )
    {
      -[DLWTcpRelaySocket setHandshaked:](self, "setHandshaked:", 1);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
      -[DLWServer setFails:](v23, "setFails:", 0);
      objc_release(v23);
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "connectedAddress"));
      -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", v24);
      objc_release(v24);
      v25 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
      v26 = -[NSMutableArray count](v25, "count");
      objc_release(v25);
      if ( v26 )
        -[DLWTcpRelaySocket sendPendingPackets](self, "sendPendingPackets");
    }
  }
  else
  {
    objc_release(v21);
  }
  v27 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
  objc_release(v27);
  if ( !v27 )
    -[DLWTcpRelaySocket readRemoteData](self, "readRemoteData");
LABEL_17:
  objc_release(v9);
  objc_release(v8);
}
