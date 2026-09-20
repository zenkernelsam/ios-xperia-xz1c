// -[DLWSSRelay initWithServer:] @ 0x1000a72c0
DLWSSRelay *__cdecl -[DLWSSRelay initWithServer:](DLWSSRelay *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSSRelay *v5; // x20
  void *v6; // x21
  __int64 v7; // x0
  __int64 v8; // x1
  __int64 v9; // x0
  DLWBackendAddress *endpoint; // x8
  objc_super v12; // [xsp+0h] [xbp-30h] BYREF

  v4 = objc_retain(a3);
  v12.receiver = self;
  v12.super_class = (Class)&OBJC_CLASS___DLWSSRelay;
  v5 = -[DLWRelay initWithServer:](&v12, "initWithServer:", v4);
  if ( v5 )
  {
    v6 = objc_msgSend(v4, "settings");
    v5->encryptor = (wa_shadowsocks_crypto_s *)sub_10017B380(v6, 1);
    v7 = sub_10017B380(v6, 0);
    v5->decryptor = (wa_shadowsocks_crypto_s *)v7;
    sub_10017B458(v5->encryptor, v7);
    v9 = objc_opt_new(&OBJC_CLASS___DLWBackendAddress, v8);
    endpoint = v5->endpoint;
    v5->endpoint = (DLWBackendAddress *)v9;
    objc_release(endpoint);
  }
  objc_release(v4);
  return v5;
}
