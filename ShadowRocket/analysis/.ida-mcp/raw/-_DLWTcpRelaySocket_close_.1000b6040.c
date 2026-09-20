// -[DLWTcpRelaySocket close] @ 0x1000b6040
void __cdecl -[DLWTcpRelaySocket close](DLWTcpRelaySocket *self, SEL a2)
{
  DLWBackend *v3; // x20
  DLWBackend *v4; // x20
  DLWChainSocket *v5; // x20
  DLWChainSocket *v6; // x20

  -[DLWRelaySocket setClosed:](self, "setClosed:", 1);
  -[DLWTcpRelaySocket setPendingWriteBytes:](self, "setPendingWriteBytes:", 0);
  -[DLWTimerRelaySocket cancelTimer](self, "cancelTimer");
  -[DLWRelaySocket setDelegate:](self, "setDelegate:", 0);
  -[DLWTcpRelaySocket closeUdpSocket](self, "closeUdpSocket");
  -[DLWTcpRelaySocket closeUdpRelaySocket](self, "closeUdpRelaySocket");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v4, "setDelegate:", 0);
    objc_release(v4);
    -[DLWTcpRelaySocket setBackend:](self, "setBackend:", 0);
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWTcpRelaySocket setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v6, "setDelegate:", 0);
    -[DLWChainSocket teardown](v6, "teardown");
    objc_release(v6);
  }
}
