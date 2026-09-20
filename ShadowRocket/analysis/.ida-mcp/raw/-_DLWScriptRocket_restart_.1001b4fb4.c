// -[DLWScriptRocket restart] @ 0x1001b4fb4
void __cdecl -[DLWScriptRocket restart](DLWScriptRocket *self, SEL a2)
{
  DLWLogger *v2; // x19
  DLWPacketTunnelProvider *v3; // x19

  if ( byte_100804E10 == 1 )
  {
    v2 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v2, "log:format:", 3, CFSTR("script restart packet tunnel"));
    objc_release(v2);
  }
  v3 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
  -[DLWPacketTunnelProvider reloadNetworkSettings](v3, "reloadNetworkSettings");
  objc_release(v3);
}
