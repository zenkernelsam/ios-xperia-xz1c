// -[DLWPacketTunnelProvider cancelTunnelStartTimeout] @ 0x100186f00 size=0x68
void __cdecl -[DLWPacketTunnelProvider cancelTunnelStartTimeout](DLWPacketTunnelProvider *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider tunnelStartTimeoutTimer](self, "tunnelStartTimeoutTimer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider tunnelStartTimeoutTimer](self, "tunnelStartTimeoutTimer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWPacketTunnelProvider setTunnelStartTimeoutTimer:](self, "setTunnelStartTimeoutTimer:", 0);
  }
}