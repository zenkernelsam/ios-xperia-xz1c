// -[DLWPacketTunnelProvider handleInterfaceDidChange] @ 0x10018af8c size=0x1cc
void __cdecl -[DLWPacketTunnelProvider handleInterfaceDidChange](DLWPacketTunnelProvider *self, SEL a2)
{
  DLWLogger *v3; // x20
  void *v4; // x20
  DLWInterfaceManager *v5; // x21
  unsigned int v6; // w22
  DLWLogger *v7; // x20
  DLWTailscaleTunnel *v8; // x20
  DLWRoutingManager *v9; // x19
  _QWORD v10[4]; // [xsp+8h] [xbp-68h] BYREF
  id v11[2]; // [xsp+28h] [xbp-48h] BYREF
  id location; // [xsp+38h] [xbp-38h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("tunnel provider handle network interface change"));
    objc_release(v3);
  }
  v4 = -[DLWPacketTunnelProvider interfaceChangeGeneration](self, "interfaceChangeGeneration");
  v5 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v6 = -[DLWInterfaceManager onlyIPv6SupportChanged](v5, "onlyIPv6SupportChanged");
  objc_release(v5);
  if ( v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("tunnel provider set tunnel network settings fast cause only ipv6 changed"));
      objc_release(v7);
    }
    -[DLWPacketTunnelProvider setFlags:](self, "setFlags:", -[DLWPacketTunnelProvider flags](self, "flags") | 0x40);
    v8 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    -[DLWTailscaleTunnel handleInterfaceDidChange](v8, "handleInterfaceDidChange");
    objc_release(v8);
    -[DLWPacketTunnelProvider setTunnelNetworkSettingsFast](self, "setTunnelNetworkSettingsFast");
  }
  else
  {
    objc_initWeak(&location, self);
    v9 = objc_retainAutoreleasedReturnValue(+[DLWRoutingManager sharedInstance](&OBJC_CLASS___DLWRoutingManager, "sharedInstance"));
    v10[0] = _NSConcreteStackBlock;
    v10[1] = 3254779904LL;
    v10[2] = sub_10018B17C;
    v10[3] = &unk_1007198D8;
    objc_copyWeak(v11, &location);
    v11[1] = v4;
    -[DLWRoutingManager reloadWithForce:block:](v9, "reloadWithForce:block:", 0, v10);
    objc_release(v9);
    objc_destroyWeak(v11);
    objc_destroyWeak(&location);
  }
}