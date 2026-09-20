// -[DLWGFWPressBackend backendConnectWithHost:onPort:isConnect:] @ 0x1001abbb8 size=0xc4
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWGFWPressBackend backendConnectWithHost:onPort:isConnect:](
        DLWGFWPressBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  DLWServer *v8; // x20
  wa_crypto_settings_s *v9; // x21

  v5 = a5;
  v6 = a4;
  -[DLWBackend setHost:](self, "setHost:", a3);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  -[DLWBackend setFlags:](self, "setFlags:", 0);
  self->encryptor = (wa_crypto_s *)calloc(1u, 0xA0u);
  self->decryptor = (wa_crypto_s *)calloc(1u, 0xA0u);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = -[DLWServer settings](v8, "settings");
  objc_release(v8);
  sub_1001B15DC(v9, self->encryptor, self->decryptor);
  return 1;
}