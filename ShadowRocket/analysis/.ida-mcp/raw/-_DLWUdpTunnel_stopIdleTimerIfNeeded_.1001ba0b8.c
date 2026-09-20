// -[DLWUdpTunnel stopIdleTimerIfNeeded] @ 0x1001ba0b8 size=0x5c
void __cdecl -[DLWUdpTunnel stopIdleTimerIfNeeded](DLWUdpTunnel *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v4 = -[NSMutableDictionary count](v3, "count");
  objc_release(v3);
  if ( !v4 )
    -[DLWUdpTunnel stopIdleTimer](self, "stopIdleTimer");
}