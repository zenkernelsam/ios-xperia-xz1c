// -[DLWXUDPPacketParser dealloc] @ 0x1000ce2c4
void __cdecl -[DLWXUDPPacketParser dealloc](DLWXUDPPacketParser *self, SEL a2)
{
  void *payload; // x0
  objc_super v4; // [xsp+0h] [xbp-20h] BYREF

  payload = self->payload;
  if ( payload )
  {
    free(payload);
    self->payload = 0;
  }
  v4.receiver = self;
  v4.super_class = (Class)&OBJC_CLASS___DLWXUDPPacketParser;
  -[DLWXUDPPacketParser dealloc](&v4, "dealloc");
}
