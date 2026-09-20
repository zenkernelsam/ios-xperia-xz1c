// -[DLWPacketTunnelProvider stopAllTunnels] @ 0x100187ba8 size=0x2a4
void __cdecl -[DLWPacketTunnelProvider stopAllTunnels](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWLogger *v3; // x20
  DLWIcmpTunnel *v4; // x19
  DLWDNSTunnel *v5; // x19
  DLWMuxManager *v6; // x19
  DLWProxyTunnel *v7; // x19
  DLWTcpTunnel *v8; // x19
  DLWTestTunnel *v9; // x19
  DLWTailscaleTunnel *v10; // x19
  DLWUdpTunnel *v11; // x19
  DLWScriptContext *v12; // x19
  id v13; // x19
  id v14; // x19
  DLWLwipRouteManager *v15; // x19
  DLWLogger *v16; // x19

  if ( (-[DLWPacketTunnelProvider flags](self, "flags") & 4) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("tunnel provider stop all tunnels"));
      objc_release(v3);
    }
    -[DLWPacketTunnelProvider setFlags:](
      self,
      "setFlags:",
      -[DLWPacketTunnelProvider flags](self, "flags") & 0xFFFFFFFB);
    -[DLWPacketTunnelProvider setFlags:](
      self,
      "setFlags:",
      -[DLWPacketTunnelProvider flags](self, "flags") & 0xFFFFFFFE);
    -[DLWPacketTunnelProvider setPacketObjectsHandler:](self, "setPacketObjectsHandler:", 0);
    -[DLWPacketTunnelProvider setPacketsHandler:](self, "setPacketsHandler:", 0);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWIcmpTunnel sharedInstance](&OBJC_CLASS___DLWIcmpTunnel, "sharedInstance"));
    -[DLWIcmpTunnel stop](v4, "stop");
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    -[DLWDNSTunnel stop](v5, "stop");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
    -[DLWMuxManager close](v6, "close");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWProxyTunnel sharedInstance](&OBJC_CLASS___DLWProxyTunnel, "sharedInstance"));
    -[DLWProxyTunnel stop](v7, "stop");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
    -[DLWTcpTunnel stop](v8, "stop");
    objc_release(v8);
    v9 = objc_retainAutoreleasedReturnValue(+[DLWTestTunnel sharedInstance](&OBJC_CLASS___DLWTestTunnel, "sharedInstance"));
    -[DLWTestTunnel stop](v9, "stop");
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    -[DLWTailscaleTunnel stop](v10, "stop");
    objc_release(v10);
    v11 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
    -[DLWUdpTunnel stop](v11, "stop");
    objc_release(v11);
    v12 = objc_retainAutoreleasedReturnValue(+[DLWScriptContext sharedInstance](&OBJC_CLASS___DLWScriptContext, "sharedInstance"));
    -[DLWScriptContext recycle](v12, "recycle");
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(+[DLWWebKitRuntimePool sharedPool](&OBJC_CLASS___DLWWebKitRuntimePool, "sharedPool"));
    objc_msgSend(v13, "flush");
    objc_release(v13);
    v14 = objc_retainAutoreleasedReturnValue(+[DLWServerManager sharedManager](&OBJC_CLASS___DLWServerManager, "sharedManager"));
    objc_msgSend(v14, "recycle");
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(+[DLWLwipRouteManager sharedInstance](&OBJC_CLASS___DLWLwipRouteManager, "sharedInstance"));
    -[DLWLwipRouteManager recycle](v15, "recycle");
    objc_release(v15);
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v16, "log:format:", 2, CFSTR("tunnel provider stop all tunnels done"));
      objc_release(v16);
    }
  }
}