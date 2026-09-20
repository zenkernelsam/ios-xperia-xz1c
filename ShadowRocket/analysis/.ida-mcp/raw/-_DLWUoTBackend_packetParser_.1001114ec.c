// -[DLWUoTBackend packetParser] @ 0x1001114ec size=0x54
DLWUoTPacketParser *__cdecl -[DLWUoTBackend packetParser](DLWUoTBackend *self, SEL a2)
{
  DLWUoTPacketParser *packetParser; // x0
  DLWUoTPacketParser *v4; // x0
  DLWUoTPacketParser *v5; // x8

  packetParser = self->_packetParser;
  if ( !packetParser )
  {
    v4 = -[DLWUoTPacketParser initWithBackend:](objc_alloc(&OBJC_CLASS___DLWUoTPacketParser), "initWithBackend:", self);
    v5 = self->_packetParser;
    self->_packetParser = v4;
    objc_release(v5);
    packetParser = self->_packetParser;
  }
  return objc_retainAutoreleaseReturnValue(packetParser);
}