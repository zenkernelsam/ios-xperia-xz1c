// -[DLWTLSBackend backendReadData:state:] @ 0x1000d900c size=0x3c0
id __cdecl -[DLWTLSBackend backendReadData:state:](DLWTLSBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  id v6; // x19
  OpenSSLContext *ossl; // x8
  __int64 v8; // x22
  __int64 v9; // x0
  __int64 v10; // x22
  __int64 v11; // x1
  NSMutableData *v12; // x22
  DLWLogger *v13; // x23
  DLWServer *v14; // x21
  NSString *v15; // x24
  NSMutableData *v16; // x22
  signed __int64 v17; // x8
  __int64 v18; // x0
  __int64 v20; // x0
  __int64 v22; // x23
  __int64 v23; // x0
  DLWLogger *v24; // x24
  DLWServer *v25; // x21
  NSString *v26; // x25
  _BYTE v27[120]; // [xsp+20h] [xbp-10D0h] BYREF
  _BYTE v28[4096]; // [xsp+98h] [xbp-1058h] BYREF

  v6 = objc_retain(a3);
  ossl = self->ossl;
  if ( !ossl )
    goto LABEL_22;
  *a4 = 0;
  v8 = sub_10035BAC0(ossl->var0);
  v9 = sub_1002A323C(v8, objc_msgSend(objc_retainAutorelease(v6), "bytes"), objc_msgSend(v6, "length"));
  v10 = v9;
  if ( (int)v9 < 1 )
  {
    if ( (v9 & 0x80000000) != 0 )
    {
      v18 = sub_1002C8D14(v9);
      sub_1002C94F4(v18, v28, 120);
      if ( byte_100804E10 == 1 )
      {
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
        v15 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v14, "uuid"));
        -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("backend tls <%@> write error => %d, %s"), v15, v10, v28);
        goto LABEL_21;
      }
LABEL_22:
      v12 = 0;
LABEL_23:
      v17 = 2;
LABEL_24:
      *a4 = v17;
      goto LABEL_25;
    }
LABEL_13:
    if ( byte_100804E10 == 1 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v14, "uuid"));
      -[DLWLogger log:format:](
        v13,
        "log:format:",
        3,
        CFSTR("backend tls <%@> write error => %d, %ld"),
        v15,
        v10,
        objc_msgSend(v6, "length"));
LABEL_21:
      objc_release(v15);
      objc_release(v14);
      objc_release(v13);
      goto LABEL_22;
    }
    goto LABEL_22;
  }
  if ( objc_msgSend(v6, "length") != (void *)(unsigned int)v9 )
    goto LABEL_13;
  -[DLWTLSBackend parseTLSRecord:](self, "parseTLSRecord:", v6);
  if ( !-[DLWTLSBackend handshaked](self, "handshaked") )
  {
    if ( !-[DLWTLSBackend backendHandshake](self, "backendHandshake") )
    {
      v12 = 0;
      goto LABEL_25;
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend earlyData](self, "earlyData"));
    objc_release(v16);
    if ( v16 )
      -[DLWTLSBackend writeEarlyData](self, "writeEarlyData");
    v12 = 0;
    v17 = 4;
    goto LABEL_24;
  }
  v11 = sub_10035C250(self->ossl->var0);
  if ( (int)v11 < 1 )
  {
    v12 = 0;
  }
  else
  {
    v12 = 0;
    do
    {
      if ( v12 )
        -[NSMutableData appendBytes:length:](v12, "appendBytes:length:", v28, (unsigned int)v11);
      else
        v12 = objc_retainAutoreleasedReturnValue(
                +[NSMutableData dataWithBytes:length:](
                  &OBJC_CLASS___NSMutableData,
                  "dataWithBytes:length:",
                  v28,
                  (unsigned int)v11));
      v11 = sub_10035C250(self->ossl->var0);
    }
    while ( (int)v11 >= 1 );
  }
  v20 = sub_10035CD3C(self->ossl->var0, v11);
  if ( (unsigned int)v20 > 6 || ((1 << v20) & 0x4D) == 0 )
  {
    v22 = v20;
    v23 = sub_1002C8D14(v20);
    sub_1002C94F4(v23, v27, 120);
    if ( byte_100804E10 == 1 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v26 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v25, "uuid"));
      -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("backend tls <%@> read error => %d, %s"), v26, v22, v27);
      objc_release(v26);
      objc_release(v25);
      objc_release(v24);
    }
    goto LABEL_23;
  }
LABEL_25:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}