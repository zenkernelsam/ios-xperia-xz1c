// -[DLWTrojanBackend dealloc] @ 0x10013e210 size=0x90
void __cdecl -[DLWTrojanBackend dealloc](DLWTrojanBackend *self, SEL a2)
{
  wa_shadowsocks_crypto_s *encryptor; // x0
  wa_shadowsocks_crypto_s *decryptor; // x0
  wa_buf_s *buf; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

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
  buf = self->buf;
  if ( buf )
  {
    sub_1000C153C(buf);
    free(self->buf);
    self->buf = 0;
  }
  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWTrojanBackend;
  -[DLWTrojanBackend dealloc](&v6, "dealloc");
}