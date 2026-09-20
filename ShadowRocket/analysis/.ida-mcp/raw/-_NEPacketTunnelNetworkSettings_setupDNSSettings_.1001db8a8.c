// -[NEPacketTunnelNetworkSettings setupDNSSettings] @ 0x1001db8a8 size=0x170
void __cdecl -[NEPacketTunnelNetworkSettings setupDNSSettings](NEPacketTunnelNetworkSettings *self, SEL a2)
{
  DLWLogger *v3; // x20
  id v4; // x20
  id v5; // x21
  NSArray *v6; // x22
  void *v7; // x20
  NSArray *v8; // x20
  void *v9; // x19
  const __CFString *v10; // [xsp+8h] [xbp-48h] BYREF
  id v11; // [xsp+10h] [xbp-40h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("tunnel network setup dns settings"));
    objc_release(v3);
  }
  v4 = objc_alloc((Class)&OBJC_CLASS___NEDNSSettings);
  v5 = objc_retainAutoreleasedReturnValue((id)sub_1000461C8());
  v11 = v5;
  v6 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v11, 1));
  v7 = objc_msgSend(v4, "initWithServers:", v6);
  -[NEPacketTunnelNetworkSettings setDNSSettings:](self, "setDNSSettings:", v7);
  objc_release(v7);
  objc_release(v6);
  objc_release(v5);
  v10 = &stru_100735290;
  v8 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v10, 1));
  v9 = objc_retainAutoreleasedReturnValue(-[NEPacketTunnelNetworkSettings DNSSettings](self, "DNSSettings"));
  objc_msgSend(v9, "setMatchDomains:", v8);
  objc_release(v9);
  objc_release(v8);
}