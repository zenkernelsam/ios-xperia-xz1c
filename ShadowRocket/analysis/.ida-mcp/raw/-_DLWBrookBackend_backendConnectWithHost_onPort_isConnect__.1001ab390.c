// -[DLWBrookBackend backendConnectWithHost:onPort:isConnect:] @ 0x1001ab390 size=0x1c4
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWBrookBackend backendConnectWithHost:onPort:isConnect:](
        DLWBrookBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x20
  wa_crypto_settings_s *v9; // x21
  DLWServer *v10; // x20
  NSString *v11; // x21
  DLWServer *v12; // x22
  NSString *v13; // x23
  unsigned __int8 v14; // w24
  DLWServer *v15; // x20
  NSString *v16; // x21
  unsigned int v17; // w22

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = -[DLWServer settings](v8, "settings");
  objc_release(v8);
  self->encryptor = (wa_shadowsocks3_crypto_s *)sub_10017B274(v9, 1);
  self->decryptor = (wa_shadowsocks3_crypto_s *)sub_10017B274(v9, 0);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v10, "obfs"));
  if ( -[NSString isEqualToString:](v11, "isEqualToString:", CFSTR("ws")) )
  {
    objc_release(v11);
    objc_release(v10);
LABEL_6:
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 4);
    return 1;
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v12, "obfs"));
  v14 = -[NSString isEqualToString:](v13, "isEqualToString:", CFSTR("websocket"));
  objc_release(v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
  if ( (v14 & 1) != 0 )
    goto LABEL_6;
  v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v15, "obfs"));
  v17 = -[NSString isEqualToString:](v16, "isEqualToString:", CFSTR("wss"));
  objc_release(v16);
  objc_release(v15);
  if ( v17 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
    goto LABEL_6;
  }
  return 1;
}