// -[DLWBrookBackend dealloc] @ 0x1001abb30 size=0x70
void __cdecl -[DLWBrookBackend dealloc](DLWBrookBackend *self, SEL a2)
{
  wa_shadowsocks3_crypto_s *encryptor; // x0
  wa_shadowsocks3_crypto_s *decryptor; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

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
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWBrookBackend;
  -[DLWBrookBackend dealloc](&v5, "dealloc");
}