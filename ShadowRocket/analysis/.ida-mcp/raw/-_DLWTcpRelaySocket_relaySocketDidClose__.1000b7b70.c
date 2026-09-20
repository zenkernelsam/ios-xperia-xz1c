// -[DLWTcpRelaySocket relaySocketDidClose:] @ 0x1000b7b70
void __cdecl -[DLWTcpRelaySocket relaySocketDidClose:](DLWTcpRelaySocket *self, SEL a2, id a3)
{
  DLWRelaySocket *v4; // x20
  DLWRelaySocket *v5; // x21
  DLWBackend *v6; // x20
  DLWBackend *v7; // x20
  DLWChainSocket *v8; // x20
  DLWChainSocket *v9; // x20
  DLWChainSocket *v10; // x20

  v4 = (DLWRelaySocket *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  objc_release(v4);
  objc_release(v5);
  if ( v5 == v4 )
  {
    -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose");
    -[DLWTcpRelaySocket closeUdpRelaySocket](self, "closeUdpRelaySocket");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
      -[DLWBackend setDelegate:](v7, "setDelegate:", 0);
      objc_release(v7);
      -[DLWTcpRelaySocket setBackend:](self, "setBackend:", 0);
    }
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
      -[DLWChainSocket setDelegate:](v9, "setDelegate:", 0);
      objc_release(v9);
      v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
      -[DLWChainSocket disconnect](v10, "disconnect");
      objc_release(v10);
      -[DLWTcpRelaySocket setSocket:](self, "setSocket:", 0);
    }
  }
}
