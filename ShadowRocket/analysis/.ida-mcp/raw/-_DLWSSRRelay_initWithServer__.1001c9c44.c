// -[DLWSSRRelay initWithServer:] @ 0x1001c9c44
DLWSSRRelay *__cdecl -[DLWSSRRelay initWithServer:](DLWSSRRelay *self, SEL a2, id a3)
{
  id v4; // x19
  DLWSSRRelay *v5; // x20
  void *v6; // x21
  void *v7; // x22
  void *v8; // x23
  __int64 **v9; // x21
  wa_shadowsocksr_ctx_s *ctx; // x8
  __int64 *v11; // x23
  __int64 (**var3)(void); // x8
  __int64 (**var2)(void); // x8
  wa_shadowsocks_crypto_s *encryptor; // x8
  wa_shadowsocksr_ctx_s *v15; // x8
  void *v16; // x21
  void *v17; // x21
  void *v18; // x21
  void *v19; // x21
  wa_shadowsocksr_ctx_s *v20; // x8
  __int64 (__fastcall *v21)($8EF4127CF77ECA3DDB612FCF233DC3A8 *); // x9
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *v22; // x9
  __int16 v23; // w0
  __int64 v25; // [xsp+0h] [xbp-90h] BYREF
  __int64 v26; // [xsp+8h] [xbp-88h]
  __int64 v27; // [xsp+10h] [xbp-80h]
  unsigned __int8 *var11; // [xsp+18h] [xbp-78h]
  __int128 v29; // [xsp+20h] [xbp-70h]
  int v30; // [xsp+30h] [xbp-60h]
  __int16 var6; // [xsp+34h] [xbp-5Ch]
  unsigned __int16 v32; // [xsp+38h] [xbp-58h]
  unsigned __int16 v33; // [xsp+3Ah] [xbp-56h]
  __int16 v34; // [xsp+3Ch] [xbp-54h]
  __int16 v35; // [xsp+3Eh] [xbp-52h]
  objc_super v36; // [xsp+50h] [xbp-40h] BYREF

  v4 = objc_retain(a3);
  v36.receiver = self;
  v36.super_class = (Class)&OBJC_CLASS___DLWSSRRelay;
  v5 = -[DLWRelay initWithServer:](&v36, "initWithServer:", v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfs"));
    v7 = objc_msgSend(objc_retainAutorelease(v6), "UTF8String");
    v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "proto"));
    v5->ctx = (wa_shadowsocksr_ctx_s *)sub_10017AAB8(v7, objc_msgSend(objc_retainAutorelease(v8), "UTF8String"));
    objc_release(v8);
    objc_release(v6);
    v9 = (__int64 **)objc_msgSend(v4, "settings");
    v5->encryptor = (wa_shadowsocks_crypto_s *)sub_10017B380(v9, 1);
    v5->decryptor = (wa_shadowsocks_crypto_s *)sub_10017B380(v9, 0);
    ctx = v5->ctx;
    if ( ctx )
    {
      v11 = *v9;
      if ( !(*v9)[1] )
      {
        var3 = (__int64 (**)(void))ctx->var3;
        if ( var3 )
          v11[1] = (*var3)();
      }
      if ( !*v11 )
      {
        var2 = (__int64 (**)(void))v5->ctx->var2;
        if ( var2 )
          *v11 = (*var2)();
      }
      v32 = (unsigned __int16)objc_msgSend(v4, "finalPort", 0, 0, 0, 0, 0, 0, 0, 0, 0);
      v30 = 7;
      encryptor = v5->encryptor;
      if ( encryptor )
      {
        var11 = encryptor->var11;
        var6 = encryptor->var6;
      }
      *((_QWORD *)&v29 + 1) = v9 + 4;
      v33 = (unsigned __int16)v9[3];
      v34 = 1452;
      v15 = v5->ctx;
      if ( v15->var3 )
      {
        v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
        v25 = sub_100162B68();
        objc_release(v16);
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "obfsParam", v25));
        v26 = sub_100162B68();
        objc_release(v17);
        v27 = v11[1];
        (*((void (__fastcall **)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int64 *))v5->ctx->var3 + 4))(
          v5->ctx->var1,
          &v25);
        v15 = v5->ctx;
      }
      if ( v15->var2 )
      {
        v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "host"));
        v25 = sub_100162B68();
        objc_release(v18);
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "protoParam"));
        v26 = sub_100162B68();
        objc_release(v19);
        v27 = *v11;
        v20 = v5->ctx;
        v21 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *))*((_QWORD *)v20->var2 + 2);
        if ( v21 )
        {
          v35 = v21(v20->var0);
          v20 = v5->ctx;
        }
        v22 = v20->var3;
        if ( v22 )
        {
          v23 = (*((__int64 (__fastcall **)($8EF4127CF77ECA3DDB612FCF233DC3A8 *))v22 + 2))(v20->var1);
          v35 += v23;
          v20 = v5->ctx;
        }
        (*((void (__fastcall **)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int64 *))v20->var2 + 4))(v20->var0, &v25);
      }
    }
  }
  objc_release(v4);
  return v5;
}
