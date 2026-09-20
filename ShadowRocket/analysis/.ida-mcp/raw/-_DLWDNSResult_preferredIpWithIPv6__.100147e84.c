// -[DLWDNSResult preferredIpWithIPv6:] @ 0x100147e84
id __cdecl -[DLWDNSResult preferredIpWithIPv6:](DLWDNSResult *self, SEL a2, bool a3)
{
  NSString *ip6; // x8
  __int64 v4; // x8

  if ( a3 )
  {
    ip6 = self->_ip6;
    if ( !ip6 )
    {
      v4 = 8;
LABEL_6:
      ip6 = *(NSString **)((char *)&self->super.isa + v4);
    }
  }
  else
  {
    ip6 = self->_ip4;
    if ( !ip6 )
    {
      v4 = 16;
      goto LABEL_6;
    }
  }
  return objc_retainAutoreleaseReturnValue(ip6);
}
