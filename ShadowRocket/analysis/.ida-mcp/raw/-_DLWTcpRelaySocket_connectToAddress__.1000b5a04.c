// -[DLWTcpRelaySocket connectToAddress:] @ 0x1000b5a04
void __cdecl -[DLWTcpRelaySocket connectToAddress:](DLWTcpRelaySocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWChainSocket *v5; // x21
  DLWRelaySocketDelegate *v6; // x22
  DLWUdpSocket *v7; // x21
  DLWUdpSocket *v8; // x21
  NSMutableArray *v9; // x21
  void *v10; // x22
  DLWChainSocket *v11; // x22
  unsigned __int8 v12; // w23
  DLWLogger *v13; // x22
  NSString *v14; // x0
  NSString *v15; // x23
  void *v16; // x24
  id v17; // [xsp+18h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket delegate](self, "delegate"));
    objc_release(v6);
    objc_release(v5);
    if ( !v6 )
    {
LABEL_6:
      v5 = 0;
      goto LABEL_7;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
      -[DLWUdpSocket connectToAddress:](v8, "connectToAddress:", v4);
      objc_release(v8);
      -[DLWTcpRelaySocket setHandshaked:](self, "setHandshaked:", 1);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
      v10 = -[NSMutableArray count](v9, "count");
      objc_release(v9);
      if ( v10 )
        -[DLWTcpRelaySocket sendPendingPackets](self, "sendPendingPackets");
      goto LABEL_6;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    v17 = 0;
    v12 = -[DLWChainSocket connectToAddress:withTimeout:error:](
            v11,
            "connectToAddress:withTimeout:error:",
            v4,
            &v17,
            5.0);
    v5 = (DLWChainSocket *)objc_retain(v17);
    objc_release(v11);
    if ( (v12 & 1) == 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket socketId](self, "socketId"));
        v15 = v14;
        if ( v5 )
        {
          v16 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket localizedDescription](v5, "localizedDescription"));
          -[DLWLogger log:format:](
            v13,
            "log:format:",
            0,
            CFSTR("relay socket <%@> connect to host error => %@"),
            v15,
            v16);
          objc_release(v16);
        }
        else
        {
          -[DLWLogger log:format:](
            v13,
            "log:format:",
            0,
            CFSTR("relay socket <%@> connect to host error => %@"),
            v14,
            CFSTR("unknown"));
        }
        objc_release(v15);
        objc_release(v13);
      }
      -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
      -[DLWTcpRelaySocket close](self, "close");
    }
  }
LABEL_7:
  objc_release(v5);
  objc_release(v4);
}
