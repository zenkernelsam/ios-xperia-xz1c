// -[DLWPacketTunnelProvider startAllTunnels] @ 0x100187e4c size=0x1a0
void __cdecl -[DLWPacketTunnelProvider startAllTunnels](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWLogger *v3; // x20
  DLWIcmpTunnel *v4; // x19
  DLWDNSTunnel *v5; // x19
  DLWTailscaleTunnel *v6; // x19
  DLWTcpTunnel *v7; // x19
  DLWUdpTunnel *v8; // x19
  DLWProxyTunnel *v9; // x19
  DLWLogger *v10; // x19

  if ( (-[DLWPacketTunnelProvider flags](self, "flags") & 4) == 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("tunnel provider start all tunnels"));
      objc_release(v3);
    }
    -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", -[DLWPacketTunnelProvider flags](self, "flags") | 4);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWIcmpTunnel sharedInstance](&OBJC_CLASS___DLWIcmpTunnel, "sharedInstance"));
    -[DLWIcmpTunnel start](v4, "start");
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    -[DLWDNSTunnel start](v5, "start");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    -[DLWTailscaleTunnel start](v6, "start");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
    -[DLWTcpTunnel start](v7, "start");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
    -[DLWUdpTunnel start](v8, "start");
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(+[DLWProxyTunnel sharedInstance](&OBJC_CLASS___DLWProxyTunnel, "sharedInstance"));
    -[DLWProxyTunnel start](v9, "start");
    objc_release(v9);
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v10, "log:format:", 2, CFSTR("tunnel provider start all tunnels done"));
      objc_release(v10);
    }
  }
}