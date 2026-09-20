// -[DLWStreamRelaySocket close] @ 0x1000fadb8
void __cdecl -[DLWStreamRelaySocket close](DLWStreamRelaySocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  DLWBackend *v4; // x20
  DLWBackend *v5; // x20
  DLWChainSocket *v6; // x20
  DLWChainSocket *v7; // x20

  -[DLWRelaySocket setClosed:](self, "setClosed:", 1);
  -[DLWRelaySocket setDelegate:](self, "setDelegate:", 0);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket pendingWrites](self, "pendingWrites"));
  -[NSMutableArray removeAllObjects](v3, "removeAllObjects");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v5, "setDelegate:", 0);
    objc_release(v5);
    -[DLWStreamRelaySocket setBackend:](self, "setBackend:", 0);
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
    -[DLWStreamRelaySocket setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v7, "setDelegate:", 0);
    -[DLWChainSocket teardown](v7, "teardown");
    objc_release(v7);
  }
}
