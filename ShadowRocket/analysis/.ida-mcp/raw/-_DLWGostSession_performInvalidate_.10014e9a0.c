// -[DLWGostSession performInvalidate] @ 0x10014e9a0 size=0xc8
void __cdecl -[DLWGostSession performInvalidate](DLWGostSession *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  __int64 v4; // x1
  DLWChainSocket *v5; // x20
  wa_shadowsocks_crypto_s *encryptor; // x0
  wa_shadowsocks_crypto_s *decryptor; // x0
  objc_super v8; // [xsp+0h] [xbp-20h] BYREF

  v8.receiver = self;
  v8.super_class = (Class)&OBJC_CLASS___DLWGostSession;
  -[DLWMuxSession performInvalidate](&v8, "performInvalidate");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
  objc_release(v3);
  if ( v3 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWGostSession socket](self, "socket"));
    -[DLWGostSession setSocket:](self, "setSocket:", 0);
    -[DLWChainSocket setDelegate:](v5, "setDelegate:", 0);
    -[DLWChainSocket teardown](v5, "teardown");
    objc_release(v5);
  }
  encryptor = self->encryptor;
  if ( encryptor )
  {
    sub_1000EB3E0(encryptor, v4);
    self->encryptor = 0;
  }
  decryptor = self->decryptor;
  if ( decryptor )
  {
    sub_1000EB3E0(decryptor, v4);
    self->decryptor = 0;
  }
}