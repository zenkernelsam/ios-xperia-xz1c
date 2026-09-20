// -[DLWTcpRelaySocket relaySocket:didConnectToAddress:] @ 0x1000b78bc
void __cdecl -[DLWTcpRelaySocket relaySocket:didConnectToAddress:](DLWTcpRelaySocket *self, SEL a2, id a3, id a4)
{
  id v6; // x20
  DLWRelaySocket *v7; // x21
  DLWRelaySocket *v8; // x22
  DLWServer *v9; // x21
  NSMutableArray *v10; // x21
  void *v11; // x22

  v6 = objc_retain(a4);
  v7 = (DLWRelaySocket *)objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  objc_release(v7);
  objc_release(v8);
  if ( v8 == v7 )
  {
    -[DLWTcpRelaySocket setHandshaked:](self, "setHandshaked:", 1);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
    -[DLWServer setFails:](v9, "setFails:", 0);
    objc_release(v9);
    -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", v6);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket packets](self, "packets"));
    v11 = -[NSMutableArray count](v10, "count");
    objc_release(v10);
    if ( v11 )
      -[DLWTcpRelaySocket sendPendingPackets](self, "sendPendingPackets");
  }
  objc_release(v6);
}
