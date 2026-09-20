// -[DLWTunnelControlChannel ensureSocketOnQueue] @ 0x1001dce44 size=0x9c
void __cdecl -[DLWTunnelControlChannel ensureSocketOnQueue](DLWTunnelControlChannel *self, SEL a2)
{
  GCDAsyncUdpSocket *v3; // x20
  GCDAsyncUdpSocket *v4; // x20
  OS_dispatch_queue *v5; // x21
  GCDAsyncUdpSocket *v6; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel socket](self, "socket"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_alloc(&OBJC_CLASS___GCDAsyncUdpSocket);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel queue](self, "queue"));
    v6 = -[GCDAsyncUdpSocket initWithDelegate:delegateQueue:](v4, "initWithDelegate:delegateQueue:", self, v5);
    -[DLWTunnelControlChannel setSocket:](self, "setSocket:", v6);
    objc_release(v6);
    objc_release(v5);
  }
}