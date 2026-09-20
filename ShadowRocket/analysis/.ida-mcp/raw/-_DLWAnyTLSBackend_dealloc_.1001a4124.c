// -[DLWAnyTLSBackend dealloc] @ 0x1001a4124 size=0x54
void __cdecl -[DLWAnyTLSBackend dealloc](DLWAnyTLSBackend *self, SEL a2)
{
  DLWAnyTLSPacketParser *packetParser; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  packetParser = self->_packetParser;
  self->_packetParser = 0;
  objc_release(packetParser);
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWAnyTLSBackend;
  -[DLWAnyTLSBackend dealloc](&v4, "dealloc");
}