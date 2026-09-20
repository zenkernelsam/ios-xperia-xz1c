// -[DLWVmessBackend packetParser] @ 0x1000ce41c size=0x54
DLWXUDPPacketParser *__cdecl -[DLWVmessBackend packetParser](DLWVmessBackend *self, SEL a2)
{
  DLWXUDPPacketParser *packetParser; // x0
  DLWXUDPPacketParser *v4; // x0
  DLWXUDPPacketParser *v5; // x8

  packetParser = self->_packetParser;
  if ( !packetParser )
  {
    v4 = -[DLWXUDPPacketParser initWithBackend:](
           objc_alloc(&OBJC_CLASS___DLWXUDPPacketParser),
           "initWithBackend:",
           self);
    v5 = self->_packetParser;
    self->_packetParser = v4;
    objc_release(v5);
    packetParser = self->_packetParser;
  }
  return objc_retainAutoreleaseReturnValue(packetParser);
}