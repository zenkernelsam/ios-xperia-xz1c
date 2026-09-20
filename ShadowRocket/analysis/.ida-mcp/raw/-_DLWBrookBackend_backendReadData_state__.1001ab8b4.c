// -[DLWBrookBackend backendReadData:state:] @ 0x1001ab8b4 size=0x220
id __cdecl -[DLWBrookBackend backendReadData:state:](DLWBrookBackend *self, SEL a2, id a3, signed __int64 *a4)
{
  NSData *v6; // x19
  signed __int64 v7; // x0
  signed __int64 v8; // x8
  __int64 v9; // x3
  bool v10; // zf
  NSData *v11; // x20
  NSData *v12; // x21
  DLWLogger *v14; // x22
  DLWServer *v15; // x21
  NSString *v16; // x23
  __int128 v17; // [xsp+10h] [xbp-60h] BYREF
  __int128 v18; // [xsp+20h] [xbp-50h]
  __int64 v19; // [xsp+30h] [xbp-40h]

  v6 = (NSData *)objc_retain(a3);
  v19 = 0;
  v17 = 0u;
  v18 = 0u;
  sub_1000C1680(&v17, -[NSData bytes](objc_retainAutorelease(v6), "bytes"), -[NSData length](v6, "length"));
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x20);
  if ( (-[DLWBackend flags](self, "flags") & 4) != 0 && (-[DLWBackend flags](self, "flags") & 8) == 0 )
  {
    v7 = -[DLWBackend httpResponseParse:](self, "httpResponseParse:", &v17);
    if ( v7 == 1 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
      if ( !(_QWORD)v18 )
      {
        v8 = 4;
        goto LABEL_23;
      }
      -[DLWBrookBackend backendHandshake](self, "backendHandshake");
    }
    else if ( v7 == 2 )
    {
      v8 = 2;
LABEL_23:
      *a4 = v8;
      sub_1000C153C(&v17);
      v12 = 0;
      goto LABEL_18;
    }
  }
  v9 = v18;
  if ( self->decryptor )
    v10 = (_QWORD)v18 == 0;
  else
    v10 = 1;
  if ( v10 )
    goto LABEL_14;
  if ( (unsigned int)sub_100110978() )
  {
    v9 = v18;
LABEL_14:
    *a4 = 0;
    if ( v9 )
    {
      v11 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v19,
                v9,
                1));
    }
    else
    {
      sub_1000C153C(&v17);
      v11 = 0;
    }
    objc_release(v6);
    v6 = objc_retain(v11);
    v12 = v6;
    goto LABEL_18;
  }
  if ( byte_100804E10 == 1 )
  {
    v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v15, "uuid"));
    -[DLWLogger log:format:](v14, "log:format:", 0, CFSTR("backend brook <%@> shadowsocks decrypt error"), v16);
    objc_release(v16);
    objc_release(v15);
    objc_release(v14);
  }
  sub_1000C153C(&v17);
  v12 = 0;
  *a4 = 1;
LABEL_18:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}