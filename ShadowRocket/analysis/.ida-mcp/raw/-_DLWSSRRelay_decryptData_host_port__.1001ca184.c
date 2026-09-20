// -[DLWSSRRelay decryptData:host:port:] @ 0x1001ca184
id __cdecl -[DLWSSRRelay decryptData:host:port:](DLWSSRRelay *self, SEL a2, id a3, id *a4, unsigned __int16 *a5)
{
  NSData *v8; // x19
  wa_shadowsocks_crypto_s *decryptor; // x0
  __int64 v10; // x2
  bool v11; // zf
  wa_shadowsocksr_ctx_s *ctx; // x8
  $8EF4127CF77ECA3DDB612FCF233DC3A8 *var2; // x9
  __int64 (__fastcall *v14)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int64 *); // x9
  int v15; // w0
  bool v16; // zf
  NSData *v17; // x20
  NSData *v18; // x20
  DLWLogger *v19; // x21
  DLWServer *v20; // x20
  NSString *v21; // x22
  __int128 v23; // [xsp+10h] [xbp-60h] BYREF
  __int128 v24; // [xsp+20h] [xbp-50h]
  __int64 v25; // [xsp+30h] [xbp-40h] BYREF

  v8 = (NSData *)objc_retain(a3);
  -[DLWRelay setTotalReceive:](self, "setTotalReceive:", (char *)-[DLWRelay totalReceive](self, "totalReceive") + 1);
  if ( !-[NSData length](v8, "length") )
    goto LABEL_24;
  v25 = 0;
  v23 = 0u;
  v24 = 0u;
  sub_1000C1680(&v23, -[NSData bytes](objc_retainAutorelease(v8), "bytes"), -[NSData length](v8, "length"));
  decryptor = self->decryptor;
  v10 = v24;
  if ( decryptor )
    v11 = (_QWORD)v24 == 0;
  else
    v11 = 1;
  if ( !v11 )
  {
    if ( !(unsigned int)sub_10017B7B0((int)decryptor, (int)&v23) )
    {
      if ( byte_100804E10 == 1 )
      {
        v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v20 = objc_retainAutoreleasedReturnValue(-[DLWRelay server](self, "server"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v20, "uuid"));
        -[DLWLogger log:format:](v19, "log:format:", 0, CFSTR("backend shadowsocksr <%@> client decrypt error"), v21);
        objc_release(v21);
        objc_release(v20);
        objc_release(v19);
      }
      goto LABEL_23;
    }
    v10 = v24;
  }
  if ( !v10
    || !v25
    || (ctx = self->ctx) != 0
    && (var2 = ctx->var2) != 0
    && (v14 = (__int64 (__fastcall *)($8EF4127CF77ECA3DDB612FCF233DC3A8 *, __int64 *))*((_QWORD *)var2 + 11)) != 0
    && ((v15 = v14(ctx->var0, &v25), *(_QWORD *)&v24 = v15 & (unsigned int)~(v15 >> 31), v15 >= 1)
      ? (v16 = v25 == 0)
      : (v16 = 1),
        v16)
    || -[DLWRelay readAddressWithBuffer:host:port:](self, "readAddressWithBuffer:host:port:", &v23, a4, a5) < 0
    || !(_QWORD)v24
    || !v25 )
  {
LABEL_23:
    sub_1000C153C(&v23);
LABEL_24:
    v18 = 0;
    goto LABEL_25;
  }
  v17 = objc_retainAutoreleasedReturnValue(
          +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
            &OBJC_CLASS___NSData,
            "dataWithBytesNoCopy:length:freeWhenDone:"));
  objc_release(v8);
  v8 = objc_retain(v17);
  v18 = v8;
LABEL_25:
  objc_release(v8);
  return objc_autoreleaseReturnValue(v18);
}
