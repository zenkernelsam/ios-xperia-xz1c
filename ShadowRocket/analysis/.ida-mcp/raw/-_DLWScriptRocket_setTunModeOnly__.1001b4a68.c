// -[DLWScriptRocket setTunModeOnly:] @ 0x1001b4a68
void __cdecl -[DLWScriptRocket setTunModeOnly:](DLWScriptRocket *self, SEL a2, bool a3)
{
  int v3; // w19
  id v4; // x20
  unsigned int v5; // w21
  id v6; // x0
  void *v7; // x20
  const __CFString *v8; // x2
  id v9; // x19
  DLWPacketTunnelProvider *v10; // x19

  v3 = a3;
  v4 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v5 = (unsigned int)objc_msgSend(v4, "supportsHTTPProxy");
  objc_release(v4);
  if ( v5 == v3 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v7 = v6;
    if ( v3 )
      v8 = CFSTR("None");
    else
      v8 = CFSTR("HTTP");
    objc_msgSend(v6, "setValue:forKey:", v8, CFSTR("group.com.liguangming.ProxyServerType"));
    objc_release(v7);
    v9 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    objc_msgSend(v9, "synchronize");
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(+[DLWPacketTunnelProvider sharedInstance](&OBJC_CLASS___DLWPacketTunnelProvider, "sharedInstance"));
    -[DLWPacketTunnelProvider resetNetworkSettings](v10, "resetNetworkSettings");
    objc_release(v10);
  }
}
