// -[DLWDNSServer needsResolve] @ 0x100077d2c
bool __cdecl -[DLWDNSServer needsResolve](DLWDNSServer *self, SEL a2)
{
  if ( !-[DLWDNSServer isTCP](self, "isTCP") && -[DLWDNSServer isPlain](self, "isPlain")
    || -[DLWDNSServer isIPv6](self, "isIPv6") )
  {
    return 0;
  }
  else
  {
    return !-[DLWDNSServer isIPv4](self, "isIPv4");
  }
}
