// -[DLWDNSIPv6Probe isCurrentProbeWithKey:generation:] @ 0x10018c74c
bool __cdecl -[DLWDNSIPv6Probe isCurrentProbeWithKey:generation:](
        DLWDNSIPv6Probe *self,
        SEL a2,
        id a3,
        unsigned __int64 a4)
{
  id v6; // x19
  NSString *v7; // x21
  unsigned __int8 v8; // w20

  v6 = objc_retain(a3);
  if ( -[DLWDNSIPv6Probe generation](self, "generation") == a4 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe inFlightKey](self, "inFlightKey"));
    v8 = -[NSString isEqualToString:](v7, "isEqualToString:", v6);
    objc_release(v7);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v6);
  return v8;
}
