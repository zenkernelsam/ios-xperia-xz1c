// -[DLWTcpRelaySocket writeProxyWithData:startWriting:] @ 0x1000b7318
void __cdecl -[DLWTcpRelaySocket writeProxyWithData:startWriting:](DLWTcpRelaySocket *self, SEL a2, id a3, bool a4)
{
  id v5; // x19
  DLWUdpSocket *v6; // x21
  DLWUdpSocket *v7; // x21
  DLWRelaySocket *v8; // x21
  NSString *v9; // x22
  DLWRelaySocket *v10; // x21
  DLWUdpSocket *v11; // x0
  DLWChainSocket *v12; // x20
  unsigned __int8 v13; // w21

  v5 = objc_retain(a3);
  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
    -[DLWUdpSocket writeData:](v7, "writeData:", v5);
LABEL_5:
    objc_release(v7);
    goto LABEL_6;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  objc_release(v8);
  if ( v8 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelayHost](self, "udpRelayHost"));
    -[DLWUdpSocket writePayload:host:port:](
      v7,
      "writePayload:host:port:",
      v5,
      v9,
      -[DLWTcpRelaySocket udpRelayPort](self, "udpRelayPort"));
    objc_release(v9);
    goto LABEL_5;
  }
  if ( !-[DLWTcpRelaySocket writeTcpData:](self, "writeTcpData:", v5) )
    goto LABEL_14;
LABEL_6:
  -[DLWRelaySocket setTransmit:](
    self,
    "setTransmit:",
    (char *)objc_msgSend(v5, "length") + -[DLWRelaySocket transmit](self, "transmit"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  if ( v10 )
  {
LABEL_13:
    objc_release(v10);
    goto LABEL_14;
  }
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
  if ( v11 )
  {
    objc_release(v11);
LABEL_12:
    v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWRelaySocket proxyOutBytes:](v10, "proxyOutBytes:", objc_msgSend(v5, "length"));
    goto LABEL_13;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  v13 = -[DLWChainSocket supportsMux](v12, "supportsMux");
  objc_release(v12);
  if ( (v13 & 1) == 0 )
    goto LABEL_12;
LABEL_14:
  objc_release(v5);
}
