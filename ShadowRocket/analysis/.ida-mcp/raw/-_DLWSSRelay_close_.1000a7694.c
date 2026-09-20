// -[DLWSSRelay close] @ 0x1000a7694
void __cdecl -[DLWSSRelay close](DLWSSRelay *self, SEL a2)
{
  wa_shadowsocks_crypto_s *encryptor; // x0
  wa_shadowsocks_crypto_s *decryptor; // x0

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
}
