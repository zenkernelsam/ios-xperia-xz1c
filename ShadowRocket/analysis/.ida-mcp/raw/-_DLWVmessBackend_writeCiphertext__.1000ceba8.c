// -[DLWVmessBackend writeCiphertext:] @ 0x1000ceba8 size=0x244
bool __cdecl -[DLWVmessBackend writeCiphertext:](DLWVmessBackend *self, SEL a2, id a3)
{
  NSData *v4; // x20
  unsigned __int8 v5; // w21
  unsigned __int8 v6; // w0
  DLWWSBackend *v7; // x21
  NSData *v8; // x22
  DLWLogger *v9; // x20
  const char *v10; // x23
  DLWServer *v11; // x21
  NSString *v12; // x22
  bool v13; // w19
  NSData *v14; // x21
  DLWBackendDelegate *v15; // x21
  __int128 v17; // [xsp+10h] [xbp-60h] BYREF
  __int128 v18; // [xsp+20h] [xbp-50h]
  __int64 v19; // [xsp+30h] [xbp-40h]

  v4 = (NSData *)objc_retain(a3);
  if ( !-[NSData length](v4, "length") )
  {
    v13 = 1;
    goto LABEL_15;
  }
  v5 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  v6 = (unsigned __int8)-[DLWBackend flags](self, "flags");
  if ( (v5 & 0x10) != 0 )
  {
    if ( (v6 & 8) == 0 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
      v19 = 0;
      v17 = 0u;
      v18 = 0u;
      sub_1000C14E4(&v17, (char *)-[NSData length](v4, "length") + 256);
      sub_1000C174C(&v17, -[NSData bytes](objc_retainAutorelease(v4), "bytes"), -[NSData length](v4, "length"));
      -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", &v17);
      v14 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                &OBJC_CLASS___NSData,
                "dataWithBytesNoCopy:length:freeWhenDone:",
                v19,
                (_QWORD)v18,
                1));
      objc_release(v4);
      v4 = v14;
    }
    goto LABEL_14;
  }
  if ( (v6 & 0x20) == 0
    || (v7 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend")),
        v8 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWWSBackend backendWriteData:](v7, "backendWriteData:", v4)),
        objc_release(v4),
        objc_release(v7),
        (v4 = v8) != 0) )
  {
LABEL_14:
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    v13 = 1;
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v15, "writeProxyWithData:startWriting:", v4, 1);
    objc_release(v15);
    goto LABEL_15;
  }
  if ( byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
      v10 = "vless";
    else
      v10 = "vmess";
    v11 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v11, "uuid"));
    -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("backend %s <%@> vless stream websocket wrap error"), v10, v12);
    objc_release(v12);
    objc_release(v11);
    objc_release(v9);
  }
  -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x100);
  v13 = 0;
  v4 = 0;
LABEL_15:
  objc_release(v4);
  return v13;
}