// -[DLWSSBackend dealloc] @ 0x1001bd4e0 size=0x88
void __cdecl -[DLWSSBackend dealloc](DLWSSBackend *self, SEL a2)
{
  wa_obfs_s *tls; // x0
  wa_shadowsocks_crypto_s *encryptor; // x0
  wa_shadowsocks_crypto_s *decryptor; // x0
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  tls = self->tls;
  if ( tls )
  {
    sub_10014E5E4(tls, a2);
    self->tls = 0;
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
  v6.super_class = (Class)&OBJC_CLASS___DLWSSBackend;
  -[DLWSSBackend dealloc](&v6, "dealloc");
}