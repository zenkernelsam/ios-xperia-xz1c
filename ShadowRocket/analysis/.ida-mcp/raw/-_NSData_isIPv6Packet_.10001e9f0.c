// -[NSData isIPv6Packet] @ 0x10001e9f0
bool __cdecl -[NSData isIPv6Packet](NSData *self, SEL a2)
{
  NSUInteger v3; // x0

  v3 = -[NSData length](self, "length");
  if ( v3 )
    LOBYTE(v3) = (*(_BYTE *)-[NSData bytes](objc_retainAutorelease(self), "bytes") & 0xF0) == 96;
  return v3;
}
