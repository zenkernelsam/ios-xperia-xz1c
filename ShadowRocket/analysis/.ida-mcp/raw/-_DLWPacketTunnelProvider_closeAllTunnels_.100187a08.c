// -[DLWPacketTunnelProvider closeAllTunnels] @ 0x100187a08 size=0x1a0
void __cdecl -[DLWPacketTunnelProvider closeAllTunnels](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWDNSTunnel *v3; // x19
  DLWMuxManager *v4; // x19
  DLWProxyTunnel *v5; // x19
  DLWTcpTunnel *v6; // x19
  DLWTestTunnel *v7; // x19
  DLWTailscaleTunnel *v8; // x19
  DLWUdpTunnel *v9; // x19
  DLWIcmpTunnel *v10; // x19

  -[DLWPacketTunnelProvider setInterfaceChangeGeneration:](
    self,
    "setInterfaceChangeGeneration:",
    (char *)-[DLWPacketTunnelProvider interfaceChangeGeneration](self, "interfaceChangeGeneration") + 1);
  -[DLWPacketTunnelProvider cancelTunnelStartTimeout](self, "cancelTunnelStartTimeout");
  -[DLWPacketTunnelProvider cancelInterfaceChangeTimer](self, "cancelInterfaceChangeTimer");
  -[DLWPacketTunnelProvider cancelInterfaceChangeActionsTimer](self, "cancelInterfaceChangeActionsTimer");
  -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", -[DLWPacketTunnelProvider flags](self, "flags") & 0xFFFFFFFB);
  -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", -[DLWPacketTunnelProvider flags](self, "flags") & 0xFFFFFFFE);
  -[DLWPacketTunnelProvider setPacketObjectsHandler:](self, "setPacketObjectsHandler:", 0);
  -[DLWPacketTunnelProvider setPacketsHandler:](self, "setPacketsHandler:", 0);
  v3 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  -[DLWDNSTunnel close](v3, "close");
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
  -[DLWMuxManager close](v4, "close");
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(+[DLWProxyTunnel sharedInstance](&OBJC_CLASS___DLWProxyTunnel, "sharedInstance"));
  -[DLWProxyTunnel stop](v5, "stop");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
  -[DLWTcpTunnel recycle](v6, "recycle");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(+[DLWTestTunnel sharedInstance](&OBJC_CLASS___DLWTestTunnel, "sharedInstance"));
  -[DLWTestTunnel recycle](v7, "recycle");
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
  -[DLWTailscaleTunnel stop](v8, "stop");
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
  -[DLWUdpTunnel recycle](v9, "recycle");
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWIcmpTunnel sharedInstance](&OBJC_CLASS___DLWIcmpTunnel, "sharedInstance"));
  -[DLWIcmpTunnel stop](v10, "stop");
  objc_release(v10);
}