// -[NSData isValidPacket] @ 0x10001e9bc
bool __cdecl -[NSData isValidPacket](NSData *self, SEL a2)
{
  unsigned __int64 v3; // x20

  v3 = -[NSData udpHeaderLength](self, "udpHeaderLength");
  return v3 <= -[NSData length](self, "length");
}
