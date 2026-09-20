// -[DLWDNSResult isExpired] @ 0x10014800c
bool __cdecl -[DLWDNSResult isExpired](DLWDNSResult *self, SEL a2)
{
  CFAbsoluteTime v2; // d0

  -[DLWDNSResult expire](self, "expire");
  return v2 < CFAbsoluteTimeGetCurrent();
}
