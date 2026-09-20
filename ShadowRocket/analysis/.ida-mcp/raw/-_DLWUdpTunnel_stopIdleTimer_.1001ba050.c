// -[DLWUdpTunnel stopIdleTimer] @ 0x1001ba050 size=0x68
void __cdecl -[DLWUdpTunnel stopIdleTimer](DLWUdpTunnel *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel idleTimer](self, "idleTimer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel idleTimer](self, "idleTimer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWUdpTunnel setIdleTimer:](self, "setIdleTimer:", 0);
  }
}