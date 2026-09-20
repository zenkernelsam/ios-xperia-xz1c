// -[DLWTcpRelaySocket udpSocketDidClose:] @ 0x1000b7708
void __cdecl -[DLWTcpRelaySocket udpSocketDidClose:](DLWTcpRelaySocket *self, SEL a2, id a3)
{
  DLWUdpSocket *v4; // x20
  DLWUdpSocket *v5; // x20
  OS_dispatch_queue *v6; // x21
  DLWUdpSocket *v7; // x20
  DLWBackend *v8; // x20
  DLWBackend *v9; // x20
  DLWChainSocket *v10; // x20
  DLWChainSocket *v11; // x20
  DLWChainSocket *v12; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-48h] BYREF
  id v14; // [xsp+28h] [xbp-28h]

  -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose", a3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpSocket](self, "udpSocket"));
    -[DLWUdpSocket synchronouslySetDelegate:](v5, "synchronouslySetDelegate:", 0);
    -[DLWTcpRelaySocket setUdpSocket:](self, "setUdpSocket:", 0);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_1000B78A8;
    block[3] = &unk_100718448;
    v14 = v5;
    v7 = objc_retain(v5);
    dispatch_async((dispatch_queue_t)v6, block);
    objc_release(v6);
    objc_release(v14);
    objc_release(v7);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
  objc_release(v8);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket backend](self, "backend"));
    -[DLWBackend setDelegate:](v9, "setDelegate:", 0);
    objc_release(v9);
    -[DLWTcpRelaySocket setBackend:](self, "setBackend:", 0);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  objc_release(v10);
  if ( v10 )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWChainSocket setDelegate:](v11, "setDelegate:", 0);
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
    -[DLWChainSocket disconnect](v12, "disconnect");
    objc_release(v12);
    -[DLWTcpRelaySocket setSocket:](self, "setSocket:", 0);
  }
}
