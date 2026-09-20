// -[DLWPacketTunnelProvider cancelInterfaceReadyTimer] @ 0x100187278 size=0xac
void __cdecl -[DLWPacketTunnelProvider cancelInterfaceReadyTimer](DLWPacketTunnelProvider *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  DLWLogger *v4; // x20
  OS_dispatch_source *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceReadyTimer](self, "interfaceReadyTimer"));
  objc_release(v3);
  if ( v3 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v4, "log:format:", 3, CFSTR("tunnel provider cancel interface ready timer"));
      objc_release(v4);
    }
    v5 = objc_retainAutoreleasedReturnValue(-[DLWPacketTunnelProvider interfaceReadyTimer](self, "interfaceReadyTimer"));
    dispatch_source_cancel((dispatch_source_t)v5);
    objc_release(v5);
    -[DLWPacketTunnelProvider setInterfaceReadyTimer:](self, "setInterfaceReadyTimer:", 0);
  }
}