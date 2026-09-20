// -[DLWSSRBackend backendHandshake] @ 0x100162730 size=0x438
bool __cdecl -[DLWSSRBackend backendHandshake](DLWSSRBackend *self, SEL a2)
{
  id v3; // x21
  char *v4; // x20
  DLWBackendAddress *v5; // x21
  wa_address_s *v6; // x22
  DLWBackendAddress *v7; // x21
  DLWServer *v8; // x22
  wa_crypto_settings_s *v9; // x21
  _QWORD *var0; // x25
  DLWServer *v11; // x22
  NSString *v12; // x23
  unsigned int v13; // w24
  id v14; // x22
  char *v15; // x0
  wa_shadowsocks_crypto_s *encryptor; // x8
  DLWServer *v17; // x20
  wa_shadowsocksr_ctx_s *ctx; // x8
  DLWServer *v19; // x20
  NSString *v20; // x21
  DLWServer *v21; // x20
  NSString *v22; // x21
  DLWServer *v23; // x20
  NSString *v24; // x21
  DLWServer *v25; // x20
  NSString *v26; // x21
  wa_shadowsocksr_ctx_s *v27; // x8
  __int64 (__fastcall *v28)($8EF4127CF77ECA3DDB612FCF233DC3A8 *); // x9
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var3; // x9
  __int16 v30; // w0
  NSData *v31; // x20
  DLWBackendDelegate *v32; // x19
  __int128 v34; // [xsp+0h] [xbp-C0h] BYREF
  __int128 v35; // [xsp+10h] [xbp-B0h]
  __int128 v36; // [xsp+20h] [xbp-A0h]
  __int128 v37; // [xsp+30h] [xbp-90h]
  __int64 v38; // [xsp+40h] [xbp-80h]
  __int128 v39; // [xsp+50h] [xbp-70h] BYREF
  __int128 v40; // [xsp+60h] [xbp-60h]
  __int64 v41; // [xsp+70h] [xbp-50h]

  if ( (-[DLWBackend flags](self, "flags") & 2) == 0 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 2);
    v41 = 0;
    v39 = 0u;
    v40 = 0u;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
    v4 = (char *)objc_msgSend(v3, "pendingProxyDataLengthForWrite");
    objc_release(v3);
    sub_1000C14E4(&v39, v4 + 258);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    v6 = -[DLWBackendAddress address](v5, "address");
    objc_release(v5);
    sub_1000C1C14(&v39, v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend endpoint](self, "endpoint"));
    -[DLWBackendAddress cleanup](v7, "cleanup");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v9 = -[DLWServer settings](v8, "settings");
    objc_release(v8);
    var0 = v9->var0;
    if ( self->encryptor )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWServer proto](v11, "proto"));
      v13 = -[NSString isEqualToString:](v12, "isEqualToString:", CFSTR("verify_sha1"));
      objc_release(v12);
      objc_release(v11);
      if ( v13 )
        sub_10017BA68(self->encryptor, &v39);
    }
    if ( v4 )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend dataSource](self, "dataSource"));
      v15 = (char *)objc_msgSend(v14, "takeProxyDataWithBytes:length:", v41 + (_QWORD)v40, v4);
      *(_QWORD *)&v40 = &v15[v40];
      objc_release(v14);
    }
    v38 = 0;
    v36 = 0u;
    v37 = 0u;
    v34 = 0u;
    v35 = 0u;
    encryptor = self->encryptor;
    if ( encryptor )
    {
      *((_QWORD *)&v35 + 1) = encryptor->var11;
      WORD2(v37) = encryptor->var6;
    }
    v17 = objc_retainAutoreleasedReturnValue(
            -[DLWBackend server](
              self,
              "server",
              v34,
              (_QWORD)v35,
              *((_QWORD *)&v35 + 1),
              v36,
              (_QWORD)v37,
              *((_QWORD *)&v37 + 1),
              v38));
    WORD4(v37) = -[DLWServer finalPort](v17, "finalPort");
    objc_release(v17);
    *((_QWORD *)&v36 + 1) = v9->var4;
    WORD5(v37) = v9->var3;
    WORD6(v37) = 1452;
    ctx = self->ctx;
    if ( ctx )
    {
      if ( !ctx->var3 )
        goto LABEL_22;
      LODWORD(v37) = get_head_size(v41, 320, 30);
      v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v19, "host"));
      *(_QWORD *)&v34 = sub_100162B68();
      objc_release(v20);
      objc_release(v19);
      v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server", (_QWORD)v34));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWServer obfsParam](v21, "obfsParam"));
      *((_QWORD *)&v34 + 1) = sub_100162B68();
      objc_release(v22);
      objc_release(v21);
      *(_QWORD *)&v35 = var0[1];
      (*((void (__fastcall **)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int128 *))self->ctx->var3 + 4))(
        self->ctx->var1,
        &v34);
      ctx = self->ctx;
      if ( ctx )
      {
LABEL_22:
        if ( ctx->var2 )
        {
          LODWORD(v37) = get_head_size(v41, 320, 30);
          v23 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v24 = objc_retainAutoreleasedReturnValue(-[DLWServer host](v23, "host"));
          *(_QWORD *)&v34 = sub_100162B68();
          objc_release(v24);
          objc_release(v23);
          v25 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v26 = objc_retainAutoreleasedReturnValue(-[DLWServer protoParam](v25, "protoParam"));
          *((_QWORD *)&v34 + 1) = sub_100162B68();
          objc_release(v26);
          objc_release(v25);
          *(_QWORD *)&v35 = *var0;
          v27 = self->ctx;
          v28 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *))*((_QWORD *)v27->var2 + 2);
          if ( v28 )
          {
            HIWORD(v37) = v28(v27->var0);
            v27 = self->ctx;
          }
          var3 = v27->var3;
          if ( var3 )
          {
            v30 = (*((__int64 (__fastcall **)($8EF4127CF77ECA3DDB612FCF233DC3A8 *))var3 + 2))(v27->var1);
            HIWORD(v37) += v30;
            v27 = self->ctx;
          }
          (*((void (__fastcall **)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int128 *))v27->var2 + 4))(v27->var0, &v34);
        }
      }
    }
    -[DLWSSRBackend encryptBuffer:](self, "encryptBuffer:", &v39);
    v31 = objc_retainAutoreleasedReturnValue(
            +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
              &OBJC_CLASS___NSData,
              "dataWithBytesNoCopy:length:freeWhenDone:",
              v41,
              (_QWORD)v40,
              1));
    v32 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v32, "writeProxyWithData:startWriting:", v31, 1);
    objc_release(v32);
    objc_release(v31);
  }
  return 1;
}