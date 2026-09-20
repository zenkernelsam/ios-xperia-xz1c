// -[DLWDNSQuery upstreamOtherId] @ 0x1000da04c
unsigned __int16 __cdecl -[DLWDNSQuery upstreamOtherId](DLWDNSQuery *self, SEL a2)
{
  if ( -[DLWDNSQuery resolve](self, "resolve")
    && !-[DLWDNSQuery supportsHTTPS](self, "supportsHTTPS")
    && (-[DLWDNSQuery supportsIPv6](self, "supportsIPv6") || -[DLWDNSQuery supportsIP4P](self, "supportsIP4P")) )
  {
    return -[DLWDNSQuery otherId](self, "otherId");
  }
  else
  {
    return -[DLWDNSQuery queryId](self, "queryId");
  }
}
