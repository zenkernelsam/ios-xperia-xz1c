// -[DLWSSBackend backendReadData:state:] @ 0x1001bd08c size=0x43c
id __cdecl -[DLWSSBackend backendReadData:state:](DLWSSBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSData *v6; // x19
  unsigned __int8 v7; // w22
  unsigned __int8 v8; // w0
  __int64 v9; // x0
  __int64 v10; // x22
  DLWLogger *v11; // x23
  DLWServer *v12; // x24
  NSString *v13; // x25
  NSData *v14; // x21
  signed __int64 v15; // x8
  DLWWSBackend *v16; // x22
  unsigned __int8 v17; // w23
  DLWWSBackend *v18; // x22
  unsigned __int8 v19; // w23
  signed __int64 v20; // x0
  DLWWSBackend *v21; // x21
  unsigned int v22; // w22
  wa_shadowsocks_crypto_s *decryptor; // x0
  bool v24; // zf
  DLWWSBackend *v25; // x22
  unsigned int v26; // w23
  NSData *v27; // x0
  NSData *v28; // x20
  DLWLogger *v29; // x22
  DLWServer *v30; // x21
  NSString *v31; // x23
  __int128 v33; // [xsp+20h] [xbp-70h] BYREF
  __int128 v34; // [xsp+30h] [xbp-60h]
  __int64 v35; // [xsp+40h] [xbp-50h]

  v6 = (NSData *)objc_retain(a3);
  v35 = 0;
  v33 = 0u;
  v34 = 0u;
  sub_1000C1680(&v33, -[NSData bytes](objc_retainAutorelease(v6), "bytes"), -[NSData length](v6, "length"));
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x100);
  if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
    v17 = -[DLWWSBackend websocketParse:](v16, "websocketParse:", &v33);
    objc_release(v16);
    if ( (v17 & 1) != 0 )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
      if ( -[DLWWSBackend headerReceived](v18, "headerReceived") )
      {
        v19 = (unsigned __int8)-[DLWBackend flags](self, "flags");
        objc_release(v18);
        if ( (v19 & 0x10) == 0 )
        {
          sub_1000C153C(&v33);
          v14 = 0;
          v15 = 4;
LABEL_43:
          *a4 = v15;
          goto LABEL_44;
        }
      }
      else
      {
        objc_release(v18);
      }
      if ( !(_QWORD)v34 )
      {
        sub_1000C153C(&v33);
        v21 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
        v22 = -[DLWWSBackend closed](v21, "closed");
        objc_release(v21);
        v14 = 0;
        v15 = 18;
        if ( !v22 )
          v15 = 1;
        goto LABEL_43;
      }
LABEL_25:
      decryptor = self->decryptor;
      if ( decryptor )
        v24 = (_QWORD)v34 == 0;
      else
        v24 = 1;
      if ( !v24 && !(unsigned int)sub_10017B7B0((int)decryptor, (int)&v33) )
      {
        if ( byte_100804E10 == 1 )
        {
          v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v30 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v31 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v30, "uuid"));
          -[DLWLogger log:format:](v29, "log:format:", 0, CFSTR("backend shadowsocks <%@> decrypt error"), v31);
          objc_release(v31);
          objc_release(v30);
          objc_release(v29);
        }
        sub_1000C153C(&v33);
        v14 = 0;
        v15 = 1;
        goto LABEL_43;
      }
      *a4 = 0;
      if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
      {
        v25 = objc_retainAutoreleasedReturnValue(-[DLWSSBackend backend](self, "backend"));
        v26 = -[DLWWSBackend closed](v25, "closed");
        objc_release(v25);
        if ( v26 )
          *a4 = 18;
      }
      if ( (_QWORD)v34 )
      {
        if ( -[DLWBackend isDatagram](self, "isDatagram") )
        {
          -[DLWUoTBackend parseWithBytes:length:](self, "parseWithBytes:length:", v35, (_QWORD)v34);
          sub_1000C153C(&v33);
          v27 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWUoTBackend backendReadNextDatagram](self, "backendReadNextDatagram"));
LABEL_39:
          v14 = v27;
          goto LABEL_44;
        }
        v28 = objc_retainAutoreleasedReturnValue(
                +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                  &OBJC_CLASS___NSData,
                  "dataWithBytesNoCopy:length:freeWhenDone:",
                  v35,
                  (_QWORD)v34,
                  1));
      }
      else
      {
        sub_1000C153C(&v33);
        v28 = 0;
      }
      objc_release(v6);
      v27 = objc_retain(v28);
      v6 = v27;
      goto LABEL_39;
    }
    goto LABEL_15;
  }
  v7 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v8 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v7 & 4) == 0 )
  {
    if ( (v8 & 8) != 0 )
    {
      v9 = sub_10014E3F4(self->tls, &v33);
      if ( (_DWORD)v9 )
      {
        if ( byte_100804E10 == 1 )
        {
          v10 = v9;
          v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v12 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v13 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v12, "uuid"));
          -[DLWLogger log:format:](
            v11,
            "log:format:",
            0,
            CFSTR("backend shadowsocks <%@> simple obfs tls error => %d, %u"),
            v13,
            v10,
            self->tls->var4);
          objc_release(v13);
          objc_release(v12);
          objc_release(v11);
        }
        sub_1000C153C(&v33);
        v14 = 0;
        v15 = 2;
        goto LABEL_43;
      }
    }
    goto LABEL_25;
  }
  if ( (v8 & 1) != 0 )
    goto LABEL_25;
  *a4 = 0;
  v20 = -[DLWBackend httpResponseParse:](self, "httpResponseParse:", &v33);
  if ( v20 == 1 )
  {
    -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
    if ( (-[DLWBackend flags](self, "flags") & 0x200) != 0 )
      *a4 = 4;
  }
  else if ( v20 == 2 )
  {
LABEL_15:
    *a4 = 2;
    goto LABEL_16;
  }
  if ( (_QWORD)v34 )
    goto LABEL_25;
LABEL_16:
  sub_1000C153C(&v33);
  v14 = 0;
LABEL_44:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v14);
}