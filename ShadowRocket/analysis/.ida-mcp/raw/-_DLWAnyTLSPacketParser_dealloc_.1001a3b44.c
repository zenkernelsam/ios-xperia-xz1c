// -[DLWAnyTLSPacketParser dealloc] @ 0x1001a3b44
void __cdecl -[DLWAnyTLSPacketParser dealloc](DLWAnyTLSPacketParser *self, SEL a2)
{
  char *payload; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  payload = self->payload;
  if ( payload )
  {
    free(payload);
    self->payload = 0;
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWAnyTLSPacketParser;
  -[DLWAnyTLSPacketParser dealloc](&v4, "dealloc");
}
