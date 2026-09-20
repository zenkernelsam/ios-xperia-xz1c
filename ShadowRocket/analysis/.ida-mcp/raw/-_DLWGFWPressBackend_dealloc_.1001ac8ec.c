// -[DLWGFWPressBackend dealloc] @ 0x1001ac8ec size=0x9c
void __cdecl -[DLWGFWPressBackend dealloc](DLWGFWPressBackend *self, SEL a2)
{
  wa_gfw_press_packet_s *packet; // x0
  wa_crypto_s *encryptor; // x0
  wa_crypto_s *decryptor; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  packet = self->packet;
  if ( packet )
  {
    if ( packet->var3.var3 )
    {
      sub_1000C153C(&packet->var3);
      packet = self->packet;
    }
    free(packet);
    self->packet = 0;
  }
  encryptor = self->encryptor;
  if ( encryptor )
  {
    sub_1000EB3E0(encryptor, a2);
    self->encryptor = 0;
  }
  decryptor = self->decryptor;
  if ( decryptor )
  {
    sub_1000EB3E0(decryptor, a2);
    self->decryptor = 0;
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWGFWPressBackend;
  -[DLWGFWPressBackend dealloc](&v6, "dealloc");
}