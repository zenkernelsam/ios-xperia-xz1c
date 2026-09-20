// -[DLWSnellBackend dealloc] @ 0x1000eab10 size=0x118
void __cdecl -[DLWSnellBackend dealloc](DLWSnellBackend *self, SEL a2)
{
  wa_obfs_s *tls; // x0
  unsigned int version; // w8
  $8852B57551C81BB510B8F36C48D450F5 *p_encryptor; // x21
  wa_shadowsocks_crypto_s *legacy; // x0
  wa_shadowsocks_crypto_s *v7; // x0
  unsigned int v8; // w8
  $8852B57551C81BB510B8F36C48D450F5 *p_decryptor; // x20
  wa_shadowsocks_crypto_s *v10; // x0
  wa_shadowsocks_crypto_s *v11; // x0
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  tls = self->tls;
  if ( tls )
  {
    sub_10014E5E4(tls, a2);
    self->tls = 0;
  }
  version = self->version;
  if ( version == 6 )
  {
    p_encryptor = &self->encryptor;
    legacy = self->encryptor.legacy;
    if ( !legacy )
      goto LABEL_12;
    sub_100158FD0(legacy, a2);
  }
  else
  {
    p_encryptor = &self->encryptor;
    v7 = self->encryptor.legacy;
    if ( version < 4 )
    {
      if ( !v7 )
        goto LABEL_12;
      sub_1000EB3E0(v7, a2);
    }
    else
    {
      if ( !v7 )
        goto LABEL_12;
      sub_100157CD4(v7, a2);
    }
  }
  p_encryptor->legacy = 0;
LABEL_12:
  v8 = self->version;
  if ( v8 == 6 )
  {
    p_decryptor = &self->decryptor;
    v10 = self->decryptor.legacy;
    if ( v10 )
    {
      sub_100158FD0(v10, a2);
LABEL_20:
      p_decryptor->legacy = 0;
    }
  }
  else
  {
    p_decryptor = &self->decryptor;
    v11 = self->decryptor.legacy;
    if ( v8 < 4 )
    {
      if ( v11 )
      {
        sub_1000EB3E0(v11, a2);
        goto LABEL_20;
      }
    }
    else if ( v11 )
    {
      sub_100157CD4(v11, a2);
      goto LABEL_20;
    }
  }
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWSnellBackend;
  -[DLWSnellBackend dealloc](&v12, "dealloc");
}