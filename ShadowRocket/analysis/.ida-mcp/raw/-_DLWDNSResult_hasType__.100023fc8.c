// -[DLWDNSResult hasType:] @ 0x100023fc8
bool __cdecl -[DLWDNSResult hasType:](DLWDNSResult *self, SEL a2, int a3)
{
  if ( a3 == 2 )
    return -[DLWDNSResult hasIPv6](self, "hasIPv6");
  if ( a3 == 1 )
    return -[DLWDNSResult hasIPv4](self, "hasIPv4");
  return -[DLWDNSResult hasAny](self, "hasAny");
}
