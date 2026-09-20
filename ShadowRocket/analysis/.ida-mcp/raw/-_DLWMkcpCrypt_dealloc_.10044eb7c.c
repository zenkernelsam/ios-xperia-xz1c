// -[DLWMkcpCrypt dealloc] @ 0x10044eb7c
void __cdecl -[DLWMkcpCrypt dealloc](DLWMkcpCrypt *self, SEL a2)
{
  evp_cipher_ctx_st *enc; // x0
  evp_cipher_ctx_st *dec; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  enc = self->enc;
  if ( enc )
  {
    sub_100266054(enc);
    self->enc = 0;
  }
  dec = self->dec;
  if ( dec )
  {
    sub_100266054(dec);
    self->dec = 0;
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWMkcpCrypt;
  -[DLWMkcpCrypt dealloc](&v5, "dealloc");
}
