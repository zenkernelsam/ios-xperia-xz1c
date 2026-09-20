// -[DLWSSRBackend encryptBuffer:] @ 0x1001632d0 size=0x1fc
bool __cdecl -[DLWSSRBackend encryptBuffer:](DLWSSRBackend *self, SEL a2, wa_buf_s *a3)
{
  wa_shadowsocksr_ctx_s *ctx; // x9
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var2; // x8
  __int64 (__fastcall *v7)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, char **); // x8
  __int64 v8; // x0
  __int64 v9; // x21
  wa_shadowsocks_crypto_s *encryptor; // x0
  wa_shadowsocksr_ctx_s *v11; // x9
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var3; // x8
  __int64 (__fastcall *v13)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, char **); // x8
  __int64 v14; // x0
  __int64 v15; // x21
  unsigned __int64 v16; // x8
  bool result; // w0
  DLWLogger *v18; // x22
  DLWServer *v19; // x20
  NSString *v20; // x23
  DLWLogger *v21; // x22
  DLWServer *v22; // x20
  NSString *v23; // x23

  if ( !a3->var2 )
    return 1;
  ctx = self->ctx;
  if ( ctx )
  {
    var2 = ctx->var2;
    if ( var2 )
    {
      v7 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, char **))*((_QWORD *)var2 + 6);
      if ( v7 )
      {
        v8 = v7(ctx->var0, &a3->var4);
        v9 = v8;
        if ( (v8 & 0x80000000) != 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v20 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v19, "uuid"));
            -[DLWLogger log:format:](
              v18,
              "log:format:",
              3,
              CFSTR("backend shadowsocksr <%@> client pre encrypt error => %d"),
              v20,
              v9);
            objc_release(v20);
            objc_release(v19);
            objc_release(v18);
          }
          v16 = 0;
          goto LABEL_18;
        }
        a3->var2 = (unsigned int)v8;
        if ( !(_DWORD)v8 )
          return 1;
      }
    }
  }
  encryptor = self->encryptor;
  if ( encryptor )
  {
    sub_10017B63C((int)encryptor, (int)a3);
    if ( !a3->var2 )
      return 1;
  }
  v11 = self->ctx;
  if ( !v11 )
    return 1;
  var3 = v11->var3;
  if ( !var3 )
    return 1;
  v13 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, char **))*((_QWORD *)var3 + 7);
  if ( !v13 )
    return 1;
  v14 = v13(v11->var1, &a3->var4);
  v15 = v14;
  if ( (v14 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v22, "uuid"));
      -[DLWLogger log:format:](
        v21,
        "log:format:",
        3,
        CFSTR("backend shadowsocksr <%@> client encode error => %d"),
        v23,
        v15);
      objc_release(v23);
      objc_release(v22);
      objc_release(v21);
    }
    v16 = 0;
    result = 0;
    goto LABEL_22;
  }
  v16 = (unsigned int)v14;
LABEL_18:
  result = 1;
LABEL_22:
  a3->var2 = v16;
  return result;
}