// -[DLWSSRBackend backendConnectWithHost:onPort:isConnect:] @ 0x10016253c size=0x1bc
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWSSRBackend backendConnectWithHost:onPort:isConnect:](
        DLWSSRBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x20
  NSString *v9; // x21
  const char *v10; // x22
  DLWServer *v11; // x23
  NSString *v12; // x24
  DLWServer *v13; // x21
  wa_crypto_settings_s *v14; // x20
  __int64 v15; // x0
  _QWORD *var0; // x21
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var3; // x8
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var2; // x8

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  if ( *(_OWORD *)&self->encryptor == 0 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWServer obfs](v8, "obfs"));
    v10 = -[NSString UTF8String](objc_retainAutorelease(v9), "UTF8String");
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](v11, "proto"));
    self->ctx = (wa_shadowsocksr_ctx_s *)sub_10017AAB8(
                                           v10,
                                           -[NSString UTF8String](objc_retainAutorelease(v12), "UTF8String"));
    objc_release(v12);
    objc_release(v11);
    objc_release(v9);
    objc_release(v8);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v14 = -[DLWServer settings](v13, "settings");
    objc_release(v13);
    self->encryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v14, 1);
    self->decryptor = (wa_shadowsocks_crypto_s *)sub_10017B274(v14, 0);
    if ( self->ctx )
    {
      v15 = sub_1000EB3B0(v14);
      var0 = v14->var0;
      if ( !*((_QWORD *)v14->var0 + 1) )
      {
        var3 = self->ctx->var3;
        if ( var3 )
        {
          v15 = (*(__int64 (__fastcall **)(__int64))var3)(v15);
          var0[1] = v15;
        }
      }
      if ( !*var0 )
      {
        var2 = self->ctx->var2;
        if ( var2 )
          *var0 = (*(__int64 (__fastcall **)(__int64))var2)(v15);
      }
      sub_1000EB310(v14);
    }
  }
  return 1;
}