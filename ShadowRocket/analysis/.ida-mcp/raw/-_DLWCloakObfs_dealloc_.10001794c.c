// -[DLWCloakObfs dealloc] @ 0x10001794c
void __cdecl -[DLWCloakObfs dealloc](DLWCloakObfs *self, SEL a2)
{
  evp_cipher_ctx_st *encryption; // x0
  evp_cipher_ctx_st *decryption; // x0
  objc_super v5; // [xsp+0h] [xbp-20h] BYREF

  if ( -[DLWCloakObfs aeadMethod](self, "aeadMethod") == 1 )
  {
    encryption = self->encryption;
    if ( encryption )
    {
      sub_100266054(encryption);
      self->encryption = 0;
    }
    decryption = self->decryption;
    if ( decryption )
    {
      sub_100266054(decryption);
      self->decryption = 0;
    }
  }
  v5.receiver = self;
  v5.super_class = (Class)&OBJC_CLASS___DLWCloakObfs;
  -[DLWCloakObfs dealloc](&v5, "dealloc");
}
