// -[DLWSSRRelay encryptData:host:port:] @ 0x1001c9f18
id __cdecl -[DLWSSRRelay encryptData:host:port:](DLWSSRRelay *self, SEL a2, id a3, id a4, unsigned __int16 a5)
{
  unsigned int v5; // w22
  id v8; // x19
  id v9; // x20
  const char *v10; // x1
  __int64 v11; // x2
  const char *v12; // x23
  wa_shadowsocksr_ctx_s *ctx; // x8
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var2; // x9
  int (__fastcall *v15)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int64 *, _QWORD, char *); // x9
  wa_shadowsocks_crypto_s *encryptor; // x0
  __int64 v17; // x3
  NSData *v18; // x21
  __int16 v20; // [xsp+Ah] [xbp-76h] BYREF
  _BYTE v21[16]; // [xsp+Ch] [xbp-74h] BYREF
  _BYTE v22[4]; // [xsp+1Ch] [xbp-64h] BYREF
  __int128 v23; // [xsp+20h] [xbp-60h] BYREF
  __int128 v24; // [xsp+30h] [xbp-50h] BYREF
  __int64 v25; // [xsp+40h] [xbp-40h] BYREF

  v5 = a5;
  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  -[DLWRelay setTotalSend:](self, "setTotalSend:", (char *)-[DLWRelay totalSend](self, "totalSend") + 1);
  v25 = 0;
  v23 = 0u;
  v24 = 0u;
  if ( inet_pton(2, (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String"), v22) )
  {
    sub_1000C14E4(&v23, (char *)objc_msgSend(v8, "length") + 64);
    sub_1000C15A0(&v23, "\x01", 1);
    v10 = v22;
    v11 = 4;
  }
  else if ( inet_pton(30, (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String"), v21) )
  {
    sub_1000C14E4(&v23, (char *)objc_msgSend(v8, "length") + 64);
    sub_1000C15A0(&v23, "\x04", 1);
    v10 = v21;
    v11 = 16;
  }
  else
  {
    v12 = (const char *)objc_msgSend(objc_retainAutorelease(v9), "UTF8String");
    sub_1000C14E4(&v23, (char *)objc_msgSend(v8, "length") + 128);
    sub_1000C15A0(&v23, "\x03", 1);
    LOBYTE(v20) = strlen(v12);
    sub_1000C15A0(&v23, &v20, 1);
    v11 = (unsigned __int8)v20;
    v10 = v12;
  }
  sub_1000C15A0(&v23, v10, v11);
  v20 = __rev16(v5);
  sub_1000C15A0(&v23, &v20, 2);
  sub_1000C15A0(&v23, objc_msgSend(objc_retainAutorelease(v8), "bytes"), objc_msgSend(v8, "length"));
  ctx = self->ctx;
  if ( ctx )
  {
    var2 = ctx->var2;
    if ( var2 )
    {
      v15 = (int (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int64 *, _QWORD, char *))*((_QWORD *)var2 + 10);
      if ( v15 )
        *(_QWORD *)&v24 = v15(ctx->var0, &v25, (unsigned int)v24, (char *)&v24 + 8);
    }
  }
  encryptor = self->encryptor;
  v17 = v24;
  if ( encryptor && (_QWORD)v24 )
  {
    sub_10017B63C((int)encryptor, (int)&v23);
    v17 = v24;
  }
  v18 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:",
            v25,
            v17,
            1));
  objc_release(v8);
  objc_release(v9);
  return objc_autoreleaseReturnValue(v18);
}
