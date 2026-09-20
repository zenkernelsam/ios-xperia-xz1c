// -[DLWAnyTLSBackend packetParser] @ 0x1001a3c14 size=0x4c
DLWAnyTLSPacketParser *__cdecl -[DLWAnyTLSBackend packetParser](DLWAnyTLSBackend *self, SEL a2)
{
  DLWAnyTLSPacketParser *packetParser; // x0
  DLWAnyTLSPacketParser *v4; // x0
  DLWAnyTLSPacketParser *v5; // x8

  packetParser = self->_packetParser;
  if ( !packetParser )
  {
    v4 = (DLWAnyTLSPacketParser *)objc_opt_new(&OBJC_CLASS___DLWAnyTLSPacketParser, a2);
    v5 = self->_packetParser;
    self->_packetParser = v4;
    objc_release(v5);
    packetParser = self->_packetParser;
  }
  return objc_retainAutoreleaseReturnValue(packetParser);
}