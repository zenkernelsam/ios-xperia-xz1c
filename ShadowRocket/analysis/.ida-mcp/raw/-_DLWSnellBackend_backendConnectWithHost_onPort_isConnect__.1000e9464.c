// -[DLWSnellBackend backendConnectWithHost:onPort:isConnect:] @ 0x1000e9464 size=0x314
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWSnellBackend backendConnectWithHost:onPort:isConnect:](
        DLWSnellBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x20
  NSString *v9; // x21
  bool result; // w0
  unsigned int version; // w8
  DLWServer *v12; // x21
  wa_crypto_settings_s *v13; // x20
  unsigned int v14; // w8
  __int64 v15; // x21
  wa_shadowsocks_crypto_s *v16; // x0
  wa_shadowsocks_crypto_s *v17; // x8
  unsigned int v18; // w9
  DLWServer *v19; // x20
  NSString *v20; // x21
  unsigned int v21; // w22
  DLWServer *v22; // x20
  NSString *v23; // x21
  unsigned int v24; // w22

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  -[DLWSnellBackend setReceivedFinal:](self, "setReceivedFinal:", 0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](v8, "proto"));
  self->version = (unsigned __int8)-[NSString intValue](v9, "intValue");
  objc_release(v9);
  objc_release(v8);
  if ( self->version )
  {
    if ( self->version > 6u )
      return 0;
  }
  else
  {
    self->version = 1;
  }
  if ( -[DLWBackend isDatagram](self, "isDatagram") && self->version < 3u )
    return 0;
  if ( -[DLWSnellBackend usesQUICProxy](self, "usesQUICProxy")
    || -[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto") )
  {
    return 1;
  }
  version = self->version;
  if ( version == 6 )
  {
    if ( self->encryptor.legacy )
      return 1;
  }
  else
  {
    if ( (version & 0xFE) != 4 && version > 3 )
      return 1;
    if ( self->encryptor.legacy )
      goto LABEL_29;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v13 = -[DLWServer settings](v12, "settings");
  objc_release(v12);
  v14 = self->version;
  if ( v14 == 6 )
  {
    v15 = -[DLWSnellBackend v6Mode](self, "v6Mode");
    self->encryptor.legacy = (wa_shadowsocks_crypto_s *)sub_1001585CC(v13, 1, v15);
    v16 = (wa_shadowsocks_crypto_s *)sub_1001585CC(v13, 0, v15);
  }
  else if ( v14 < 4 )
  {
    self->encryptor.legacy = (wa_shadowsocks_crypto_s *)sub_100157AC8(v13, 1);
    v16 = (wa_shadowsocks_crypto_s *)sub_100157AC8(v13, 0);
  }
  else
  {
    self->encryptor.legacy = (wa_shadowsocks_crypto_s *)sub_100157B90(v13, 1);
    v16 = (wa_shadowsocks_crypto_s *)sub_100157B90(v13, 0);
  }
  v17 = v16;
  self->decryptor.legacy = v16;
  v18 = self->version;
  if ( v18 == 6 )
  {
    result = 0;
    if ( !self->encryptor.legacy || !v17 )
      return result;
    return 1;
  }
  if ( (v18 & 0xFE) != 4 && v18 > 3 )
    return 1;
  result = 0;
  if ( self->encryptor.legacy && v17 )
  {
LABEL_29:
    v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v19, "obfs"));
    v21 = -[NSString isEqualToString:](v20, "isEqualToString:", CFSTR("http"));
    objc_release(v20);
    objc_release(v19);
    if ( v21 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
    }
    else if ( self->version <= 5u )
    {
      v22 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v22, "obfs"));
      v24 = -[NSString isEqualToString:](v23, "isEqualToString:", CFSTR("tls"));
      objc_release(v23);
      objc_release(v22);
      if ( v24 )
        self->tls = (wa_obfs_s *)sub_10014E5D8(-[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](
                                                                                            self,
                                                                                            "flags") | 8));
    }
    return 1;
  }
  return result;
}