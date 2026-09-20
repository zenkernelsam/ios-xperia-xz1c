// -[DLWDNSTunnel updateIPv6Preference] @ 0x1000dc354 size=0xac
void __cdecl -[DLWDNSTunnel updateIPv6Preference](DLWDNSTunnel *self, SEL a2)
{
  DLWDNSIPv6Probe *v3; // x20
  DLWDNSTunnel *v4; // x0
  __int64 v5; // x2
  DLWDNSIPv6Probe *v6; // x20

  if ( -[DLWDNSTunnel supportsIPv4](self, "supportsIPv4") || !-[DLWDNSTunnel isIPv6Enabled](self, "isIPv6Enabled") )
  {
    if ( -[DLWDNSTunnel supportsIPv6](self, "supportsIPv6") || -[DLWDNSTunnel isIPv6Enabled](self, "isIPv6Enabled") )
    {
      -[DLWDNSTunnel testIPv6Enabled](self, "testIPv6Enabled");
      return;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel ipv6Probe](self, "ipv6Probe"));
    -[DLWDNSIPv6Probe cancel](v6, "cancel");
    objc_release(v6);
    v4 = self;
    v5 = 0;
  }
  else
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel ipv6Probe](self, "ipv6Probe"));
    -[DLWDNSIPv6Probe cancel](v3, "cancel");
    objc_release(v3);
    v4 = self;
    v5 = 1;
  }
  -[DLWDNSTunnel setPreferIPv6:](v4, "setPreferIPv6:", v5);
}