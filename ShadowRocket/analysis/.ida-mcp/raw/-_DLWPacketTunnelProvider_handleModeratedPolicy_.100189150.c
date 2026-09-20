// -[DLWPacketTunnelProvider handleModeratedPolicy] @ 0x100189150 size=0x10c
void __cdecl -[DLWPacketTunnelProvider handleModeratedPolicy](DLWPacketTunnelProvider *self, SEL a2)
{
  id v2; // x19
  unsigned __int8 v3; // w20
  DLWProxyTunnel *v4; // x19
  DLWTcpTunnel *v5; // x19
  DLWUdpTunnel *v6; // x19
  DLWMuxManager *v7; // x19
  DLWDNSTunnel *v8; // x19

  v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v3 = (unsigned __int8)objc_msgSend(v2, "boolForKey:", CFSTR("group.com.liguangming.ModeratedPolicyMechanism"));
  objc_release(v2);
  if ( (v3 & 1) == 0 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWProxyTunnel sharedInstance](&OBJC_CLASS___DLWProxyTunnel, "sharedInstance"));
    -[DLWProxyTunnel closeProxySockets](v4, "closeProxySockets");
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
    -[DLWTcpTunnel closeProxySockets](v5, "closeProxySockets");
    objc_release(v5);
    v6 = objc_retainAutoreleasedReturnValue(+[DLWUdpTunnel sharedInstance](&OBJC_CLASS___DLWUdpTunnel, "sharedInstance"));
    -[DLWUdpTunnel closeProxySockets](v6, "closeProxySockets");
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(+[DLWMuxManager sharedInstance](&OBJC_CLASS___DLWMuxManager, "sharedInstance"));
    -[DLWMuxManager close](v7, "close");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    -[DLWDNSTunnel reset](v8, "reset");
    objc_release(v8);
  }
}