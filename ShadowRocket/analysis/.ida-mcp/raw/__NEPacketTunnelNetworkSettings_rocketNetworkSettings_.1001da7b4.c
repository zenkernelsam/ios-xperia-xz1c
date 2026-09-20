// +[NEPacketTunnelNetworkSettings rocketNetworkSettings] @ 0x1001da7b4 size=0x84
id __cdecl +[NEPacketTunnelNetworkSettings rocketNetworkSettings](id a1, SEL a2)
{
  void *v2; // x19
  NSNumber *v3; // x20

  v2 = objc_msgSend(
         objc_alloc((Class)&OBJC_CLASS___NEPacketTunnelNetworkSettings),
         "initWithTunnelRemoteAddress:",
         CFSTR("127.0.0.1"));
  if ( v2 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithInt:](&OBJC_CLASS___NSNumber, "numberWithInt:", 4064));
    objc_msgSend(v2, "setMTU:", v3);
    objc_release(v3);
    objc_msgSend(v2, "setupDNSSettings");
    objc_msgSend(v2, "setupIPSettings");
    objc_msgSend(v2, "setupProxySettings");
  }
  return objc_autoreleaseReturnValue(v2);
}