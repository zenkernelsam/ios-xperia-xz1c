// -[DLWSnellBackend backendReadData:state:] @ 0x1000ea37c size=0x5a8
id __cdecl -[DLWSnellBackend backendReadData:state:](DLWSnellBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSData *v6; // x19
  NSData *v7; // x0
  NSData *v8; // x21
  signed __int64 v9; // x0
  unsigned int version; // w9
  int v11; // w0
  int v12; // w22
  wa_shadowsocks_crypto_s *legacy; // x8
  DLWLogger *v14; // x22
  DLWServer *v15; // x21
  NSString *v16; // x23
  signed __int64 v17; // x8
  DLWLogger *v18; // x20
  DLWServer *v19; // x21
  NSString *v20; // x22
  NSData *v22; // x22
  NSData *v23; // x21
  DLWLogger *v24; // x19
  DLWServer *v25; // x21
  NSString *v26; // x22
  __int128 v27; // [xsp+20h] [xbp-90h] BYREF
  __int128 v28; // [xsp+30h] [xbp-80h]
  _BYTE *v29; // [xsp+40h] [xbp-70h]
  int v30; // [xsp+4Ch] [xbp-64h] BYREF
  __int128 v31; // [xsp+50h] [xbp-60h] BYREF
  __int128 v32; // [xsp+60h] [xbp-50h]
  _BYTE *v33; // [xsp+70h] [xbp-40h]

  v6 = (NSData *)objc_retain(a3);
  if ( !-[DLWSnellBackend usesQUICProxy](self, "usesQUICProxy") )
  {
    v33 = 0;
    v31 = 0u;
    v32 = 0u;
    sub_1000C1680(&v31, -[NSData bytes](objc_retainAutorelease(v6), "bytes"), -[NSData length](v6, "length"));
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x40);
    if ( -[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto")
      || (-[DLWBackend flags](self, "flags") & 4) == 0 )
    {
      if ( !-[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto")
        && (-[DLWBackend flags](self, "flags") & 8) != 0
        && (unsigned int)sub_10014E3F4(self->tls, &v31) )
      {
LABEL_28:
        sub_1000C153C(&v31);
LABEL_29:
        v8 = 0;
        v17 = 2;
LABEL_42:
        *a4 = v17;
        goto LABEL_43;
      }
LABEL_16:
      v30 = 0;
      if ( -[DLWSnellBackend usesSessionCrypto](self, "usesSessionCrypto") )
        goto LABEL_23;
      version = self->version;
      if ( version == 6 )
      {
        v29 = 0;
        v27 = 0u;
        v28 = 0u;
        v11 = sub_1001597C0(self->decryptor.legacy, &v31, &v27, &v30, -[DLWBackend isDatagram](self, "isDatagram"));
      }
      else
      {
        if ( version < 4 )
        {
          v12 = sub_100110978(self->decryptor.legacy, &v31);
          if ( -[DLWSnellBackend isMux](self, "isMux") )
            v30 = sub_100157B80(self->decryptor.legacy);
LABEL_22:
          if ( !v12 )
            goto LABEL_26;
LABEL_23:
          if ( self->version <= 3u )
          {
            legacy = self->decryptor.legacy;
            if ( legacy )
            {
              if ( legacy->var5 )
              {
LABEL_26:
                if ( byte_100804E10 == 1 )
                {
                  v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                  v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
                  v16 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v15, "uuid"));
                  -[DLWLogger log:format:](v14, "log:format:", 0, CFSTR("backend snell <%@> decrypt error"), v16);
                  objc_release(v16);
                  objc_release(v15);
                  objc_release(v14);
                }
                goto LABEL_28;
              }
            }
          }
          if ( v30 )
          {
            if ( !-[DLWSnellBackend isMux](self, "isMux") )
            {
              sub_1000C153C(&v31);
              v8 = 0;
              v17 = 18;
              goto LABEL_42;
            }
            -[DLWSnellBackend setReceivedFinal:](self, "setReceivedFinal:", 1);
          }
          if ( (_QWORD)v32 )
          {
            if ( -[DLWSnellBackend isMux](self, "isMux") )
            {
LABEL_52:
              v23 = objc_retainAutoreleasedReturnValue(
                      +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                        &OBJC_CLASS___NSData,
                        "dataWithBytesNoCopy:length:freeWhenDone:",
                        v33,
                        (_QWORD)v32,
                        1));
              objc_release(v6);
LABEL_53:
              *a4 = 0;
              v7 = v23;
              goto LABEL_3;
            }
            if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
              goto LABEL_62;
            if ( *v33 )
            {
              *a4 = 2;
              if ( byte_100804E10 == 1 )
              {
                v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
                v20 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v19, "uuid"));
                -[DLWLogger log:format:](
                  v18,
                  "log:format:",
                  0,
                  CFSTR("backend snell <%@> connect error => %.*s"),
                  v20,
                  (unsigned int)(v32 - 2),
                  v33 + 2);
                objc_release(v20);
                objc_release(v19);
                objc_release(v18);
              }
              goto LABEL_47;
            }
            -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x20);
            sub_1000C189C(&v31, 0);
            if ( (_QWORD)v32 )
            {
LABEL_62:
              if ( -[DLWBackend isDatagram](self, "isDatagram") )
              {
                v22 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWSnellBackend dataFromUDPBuffer:](self, "dataFromUDPBuffer:", &v31));
                objc_release(v6);
                if ( v22 )
                {
                  *a4 = 0;
                  v7 = v22;
                  goto LABEL_3;
                }
                if ( byte_100804E10 == 1 )
                {
                  v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                  v25 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
                  v26 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v25, "uuid"));
                  -[DLWLogger log:format:](v24, "log:format:", 0, CFSTR("backend snell <%@> invalid udp response"), v26);
                  objc_release(v26);
                  objc_release(v25);
                  objc_release(v24);
                }
                sub_1000C153C(&v31);
                v6 = 0;
                goto LABEL_29;
              }
              goto LABEL_52;
            }
            sub_1000C153C(&v31);
            if ( -[DLWBackend isDatagram](self, "isDatagram") )
            {
              v23 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWSnellBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
              objc_release(v6);
              if ( v23 )
                goto LABEL_53;
              v6 = 0;
            }
          }
          else
          {
            sub_1000C153C(&v31);
          }
          v8 = 0;
          v17 = 1;
          goto LABEL_42;
        }
        v29 = 0;
        v27 = 0u;
        v28 = 0u;
        v11 = sub_100158104(self->decryptor.legacy, &v31, &v27, &v30, -[DLWBackend isDatagram](self, "isDatagram"));
      }
      v12 = v11;
      sub_1000C153C(&v31);
      v31 = v27;
      v32 = v28;
      v33 = v29;
      goto LABEL_22;
    }
    if ( (-[DLWBackend flags](self, "flags") & 1) != 0 )
      goto LABEL_16;
    v9 = -[DLWBackend httpResponseParse:](self, "httpResponseParse:", &v31);
    if ( v9 == 1 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
    }
    else if ( v9 == 2 )
    {
      *a4 = 2;
      goto LABEL_47;
    }
    if ( (_QWORD)v32 )
      goto LABEL_16;
    *a4 = 0;
LABEL_47:
    sub_1000C153C(&v31);
    v8 = 0;
    goto LABEL_43;
  }
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x40);
  *a4 = 0;
  v7 = v6;
LABEL_3:
  v6 = objc_retain(v7);
  v8 = v6;
LABEL_43:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v8);
}