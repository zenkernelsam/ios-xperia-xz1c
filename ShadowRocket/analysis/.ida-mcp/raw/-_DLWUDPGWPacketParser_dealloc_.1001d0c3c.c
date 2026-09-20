// -[DLWUDPGWPacketParser dealloc] @ 0x1001d0c3c
void __cdecl -[DLWUDPGWPacketParser dealloc](DLWUDPGWPacketParser *self, SEL a2)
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
  v4.super_class = (Class)&OBJC_CLASS___DLWUDPGWPacketParser;
  -[DLWUDPGWPacketParser dealloc](&v4, "dealloc");
}
