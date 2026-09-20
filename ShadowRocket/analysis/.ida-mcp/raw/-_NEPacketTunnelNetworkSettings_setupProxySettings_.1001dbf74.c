// -[NEPacketTunnelNetworkSettings setupProxySettings] @ 0x1001dbf74 size=0x184
void __cdecl -[NEPacketTunnelNetworkSettings setupProxySettings](NEPacketTunnelNetworkSettings *self, SEL a2)
{
  DLWLogger *v3; // x20
  DLWRuleManager *v4; // x21
  unsigned __int64 v5; // x20
  unsigned int v6; // w22
  DLWLogger *v8; // x19

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 2, CFSTR("tunnel network setup proxy settings"));
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v5 = -[DLWRuleManager compatibilityMode](v4, "compatibilityMode");
  objc_release(v4);
  if ( v5 <= 5 )
  {
    if ( ((1LL << v5) & 0x16) != 0 )
    {
      v6 = 1;
      goto LABEL_8;
    }
    if ( ((1LL << v5) & 0x28) != 0 )
      goto LABEL_15;
  }
  v4 = (DLWRuleManager *)objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v6 = (unsigned int)-[DLWRuleManager supportsHTTPProxy](v4, "supportsHTTPProxy");
LABEL_8:
  if ( v5 > 4 || ((1LL << v5) & 0x16) == 0 )
  {
    objc_release(v4);
    if ( v6 )
      goto LABEL_13;
  }
  else if ( v6 )
  {
LABEL_13:
    -[NEPacketTunnelNetworkSettings setupHTTPProxySettings:](self, "setupHTTPProxySettings:", v5);
    return;
  }
LABEL_15:
  if ( byte_100804E10 == 1 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v8, "log:format:", 2, CFSTR("tunnel network setup tun only mode"));
    objc_release(v8);
  }
}