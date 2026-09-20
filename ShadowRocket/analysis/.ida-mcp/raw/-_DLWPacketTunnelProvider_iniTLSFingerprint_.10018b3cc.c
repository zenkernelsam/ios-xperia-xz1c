// -[DLWPacketTunnelProvider iniTLSFingerprint] @ 0x10018b3cc size=0x80
void __cdecl -[DLWPacketTunnelProvider iniTLSFingerprint](DLWPacketTunnelProvider *self, SEL a2)
{
  id v2; // x19
  void *v3; // x20
  GCDSSLSessionCache *v4; // x19

  v2 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v2, "stringForKey:", CFSTR("group.com.liguangming.TcpFingerprint")));
  objc_release(v2);
  v4 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  -[GCDSSLSessionCache setFingerprint:](v4, "setFingerprint:", v3);
  objc_release(v4);
  objc_release(v3);
}