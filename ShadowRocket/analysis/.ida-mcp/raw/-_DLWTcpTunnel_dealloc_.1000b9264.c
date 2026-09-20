// -[DLWTcpTunnel dealloc] @ 0x1000b9264 size=0xa4
void __cdecl -[DLWTcpTunnel dealloc](DLWTcpTunnel *self, SEL a2)
{
  DLWTcpMatchScheduler *v3; // x20
  tcp_pcb *listener; // x0
  tcp_pcb *listener6; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  -[DLWTcpTunnel stop](self, "stop");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpTunnel matchScheduler](self, "matchScheduler"));
  -[DLWTcpMatchScheduler invalidate](v3, "invalidate");
  objc_release(v3);
  listener = self->listener;
  if ( listener )
  {
    tcp_accept(listener, 0);
    tcp_close(self->listener);
    self->listener = 0;
  }
  listener6 = self->listener6;
  if ( listener6 )
  {
    tcp_accept(listener6, 0);
    tcp_close(self->listener6);
    self->listener6 = 0;
  }
  netif_remove(&self->tunif);
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWTcpTunnel;
  -[DLWTcpTunnel dealloc](&v6, "dealloc");
}