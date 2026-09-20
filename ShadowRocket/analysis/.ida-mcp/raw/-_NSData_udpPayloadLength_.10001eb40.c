// -[NSData udpPayloadLength] @ 0x10001eb40
unsigned __int64 __cdecl -[NSData udpPayloadLength](NSData *self, SEL a2)
{
  NSUInteger v3; // x20

  v3 = -[NSData length](self, "length");
  return v3 - -[NSData udpHeaderLength](self, "udpHeaderLength");
}
