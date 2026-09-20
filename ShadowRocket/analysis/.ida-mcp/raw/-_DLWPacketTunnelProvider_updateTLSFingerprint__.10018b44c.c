// -[DLWPacketTunnelProvider updateTLSFingerprint:] @ 0x10018b44c size=0x54
void __cdecl -[DLWPacketTunnelProvider updateTLSFingerprint:](DLWPacketTunnelProvider *self, SEL a2, id a3)
{
  id v3; // x20
  GCDSSLSessionCache *v4; // x19

  v3 = objc_retain(a3);
  v4 = objc_retainAutoreleasedReturnValue(+[GCDSSLSessionCache sharedInstance](&OBJC_CLASS___GCDSSLSessionCache, "sharedInstance"));
  -[GCDSSLSessionCache setFingerprint:](v4, "setFingerprint:", v3);
  objc_release(v3);
  objc_release(v4);
}