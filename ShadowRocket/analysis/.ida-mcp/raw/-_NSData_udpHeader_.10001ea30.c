// -[NSData udpHeader] @ 0x10001ea30
id __cdecl -[NSData udpHeader](NSData *self, SEL a2)
{
  return -[NSData subdataWithRange:](self, "subdataWithRange:", 0, -[NSData udpHeaderLength](self, "udpHeaderLength"));
}
