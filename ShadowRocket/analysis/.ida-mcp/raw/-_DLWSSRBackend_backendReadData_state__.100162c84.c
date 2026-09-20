// -[DLWSSRBackend backendReadData:state:] @ 0x100162c84 size=0x4ac
id __cdecl -[DLWSSRBackend backendReadData:state:](DLWSSRBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSData *v6; // x19
  wa_shadowsocksr_ctx_s *ctx; // x9
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var3; // x8
  __int64 (__fastcall *v9)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, _QWORD *, _QWORD, char *, int *); // x8
  __int64 v10; // x0
  __int64 v11; // x22
  wa_shadowsocksr_ctx_s *v12; // x9
  __int64 (__fastcall *v13)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, _QWORD *, _QWORD, char *); // x8
  __int64 v14; // x0
  __int64 v15; // x22
  NSData *v16; // x22
  DLWBackendDelegate *v17; // x21
  wa_shadowsocks_crypto_s *decryptor; // x0
  __int64 v19; // x8
  bool v20; // zf
  wa_shadowsocksr_ctx_s *v21; // x10
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var2; // x9
  __int64 (__fastcall *v23)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, _QWORD *, __int64, char *); // x9
  __int64 v24; // x0
  __int64 v25; // x22
  NSData *v26; // x21
  NSData *v27; // x21
  DLWLogger *v28; // x22
  DLWServer *v29; // x23
  NSString *v30; // x24
  DLWLogger *v31; // x0
  DLWLogger *v32; // x23
  DLWServer *v33; // x24
  NSString *v34; // x25
  DLWLogger *v35; // x23
  DLWServer *v36; // x24
  NSString *v37; // x25
  DLWLogger *v38; // x23
  DLWServer *v39; // x21
  NSString *v40; // x24
  signed __int64 v41; // x8
  int v43; // [xsp+1Ch] [xbp-74h] BYREF
  __int128 v44; // [xsp+20h] [xbp-70h] BYREF
  __int128 v45; // [xsp+30h] [xbp-60h] BYREF
  _QWORD v46[2]; // [xsp+40h] [xbp-50h] BYREF

  v6 = (NSData *)objc_retain(a3);
  v46[0] = 0;
  v44 = 0u;
  v45 = 0u;
  sub_1000C1680(&v44, -[NSData bytes](objc_retainAutorelease(v6), "bytes"), -[NSData length](v6, "length"));
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x2000);
  ctx = self->ctx;
  if ( !ctx )
    goto LABEL_11;
  var3 = ctx->var3;
  if ( !var3 )
    goto LABEL_11;
  v9 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, _QWORD *, _QWORD, char *, int *))*((_QWORD *)var3 + 8);
  if ( !v9 )
    goto LABEL_11;
  v43 = 0;
  v10 = v9(ctx->var1, v46, (unsigned int)v45, (char *)&v45 + 8, &v43);
  v11 = v10;
  if ( (v10 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v33 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v34 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v33, "uuid"));
      -[DLWLogger log:format:](
        v32,
        "log:format:",
        0,
        CFSTR("backend shadowsocksr <%@> client decode error => %d"),
        v34,
        v11);
      objc_release(v34);
      objc_release(v33);
      objc_release(v32);
    }
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x1000);
    goto LABEL_33;
  }
  *(_QWORD *)&v45 = (unsigned int)v10;
  if ( v43 )
  {
    v12 = self->ctx;
    v13 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, _QWORD *, _QWORD, char *))*((_QWORD *)v12->var3
                                                                                                 + 7);
    if ( v13 )
    {
      v14 = v13(v12->var1, v46, 0, (char *)&v45 + 8);
      v15 = v14;
      if ( (v14 & 0x80000000) != 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v39 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v40 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v39, "uuid"));
          -[DLWLogger log:format:](
            v38,
            "log:format:",
            3,
            CFSTR("backend shadowsocksr <%@> client encode error => %d"),
            v40,
            v15);
          objc_release(v40);
          objc_release(v39);
          objc_release(v38);
        }
        v41 = 2;
      }
      else
      {
        if ( (_DWORD)v14 )
        {
          v16 = objc_retainAutoreleasedReturnValue(
                  +[NSData dataWithBytes:length:](
                    &OBJC_CLASS___NSData,
                    "dataWithBytes:length:",
                    v46[0],
                    (unsigned int)v14));
          v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
          -[DLWBackendDelegate writeProxyWithData:startWriting:](v17, "writeProxyWithData:startWriting:", v16, 0);
          objc_release(v17);
          *a4 = 1;
          objc_release(v16);
LABEL_41:
          sub_1000C153C(&v44);
          goto LABEL_42;
        }
        v41 = 1;
      }
      *a4 = v41;
      goto LABEL_41;
    }
  }
  if ( !(_DWORD)v10 )
  {
LABEL_33:
    sub_1000C153C(&v44);
    *a4 = 1;
LABEL_42:
    v27 = 0;
    goto LABEL_43;
  }
LABEL_11:
  decryptor = self->decryptor;
  v19 = v45;
  if ( decryptor )
    v20 = (_QWORD)v45 == 0;
  else
    v20 = 1;
  if ( !v20 )
  {
    if ( !(unsigned int)sub_10017B7B0((int)decryptor, (int)&v44) )
    {
      if ( byte_100804E10 != 1 )
      {
LABEL_28:
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x1000);
        goto LABEL_29;
      }
      v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v29 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v29, "uuid"));
      -[DLWLogger log:format:](v28, "log:format:", 0, CFSTR("backend shadowsocksr <%@> client decrypt error"), v30);
      objc_release(v30);
      objc_release(v29);
      v31 = v28;
LABEL_27:
      objc_release(v31);
      goto LABEL_28;
    }
    v19 = v45;
  }
  if ( !v19 )
    goto LABEL_29;
  v21 = self->ctx;
  if ( !v21 )
    goto LABEL_24;
  var2 = v21->var2;
  if ( !var2 )
    goto LABEL_24;
  v23 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, _QWORD *, __int64, char *))*((_QWORD *)var2 + 9);
  if ( !v23 )
    goto LABEL_24;
  v24 = v23(v21->var0, v46, v19, (char *)&v45 + 8);
  if ( !(_DWORD)v24 )
  {
LABEL_29:
    sub_1000C153C(&v44);
    v27 = 0;
    *a4 = 1;
    goto LABEL_43;
  }
  v25 = v24;
  if ( (v24 & 0x80000000) != 0 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_28;
    v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v36 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v37 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v36, "uuid"));
    -[DLWLogger log:format:](
      v35,
      "log:format:",
      0,
      CFSTR("backend shadowsocksr <%@> client post decrypt error => %d"),
      v37,
      v25);
    objc_release(v37);
    objc_release(v36);
    v31 = v35;
    goto LABEL_27;
  }
  v19 = (unsigned int)v24;
  *(_QWORD *)&v45 = (unsigned int)v24;
LABEL_24:
  v26 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v46[0],
            v19,
            1));
  objc_release(v6);
  *a4 = 0;
  v6 = objc_retain(v26);
  v27 = v6;
LABEL_43:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v27);
}