// -[DLWPacketTunnelProvider cancelInterfaceChangeActionsTimer] @ 0x100187324 size=0x68
void __cdecl -[DLWPacketTunnelProvider cancelInterfaceChangeActionsTimer](DLWPacketTunnelProvider *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceChangeActionsTimer](self, "interfaceChangeActionsTimer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceChangeActionsTimer](self, "interfaceChangeActionsTimer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWPacketTunnelProvider setInterfaceChangeActionsTimer:](self, "setInterfaceChangeActionsTimer:", 0);
  }
}