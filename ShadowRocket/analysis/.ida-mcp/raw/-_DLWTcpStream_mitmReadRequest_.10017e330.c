// -[DLWTcpStream mitmReadRequest] @ 0x10017e330
void __cdecl -[DLWTcpStream mitmReadRequest](DLWTcpStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  NSMutableData *v4; // x21
  _BYTE *v5; // x20
  void *v6; // x20
  OpenSSLContext *mitmSSLRef; // x0
  int v8; // w22
  DLWHTTP2MitmSession *v9; // x23
  DLWHTTP2MitmSession *v10; // x23
  NSMutableData *v11; // x23
  NSNumber *v12; // x24
  DLWHTTP2MitmSession *v13; // x21
  NSMutableData *v14; // x21
  _BYTE *v15; // x22
  void *v16; // x21
  void *v17; // x20
  DLWHTTPParser *v18; // x22
  NSMutableData *v19; // x23
  NSString *v20; // x20
  NSString *v21; // x20
  id v22; // x19
  _QWORD v23[4]; // [xsp+20h] [xbp-1090h] BYREF
  id v24; // [xsp+40h] [xbp-1070h]
  __int64 v25; // [xsp+48h] [xbp-1068h] BYREF
  _BYTE v26[4096]; // [xsp+50h] [xbp-1060h] BYREF

  v25 = 0;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
    v5 = -[NSMutableData length](v4, "length");
  }
  else
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFFB);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFFD);
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800000);
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData data](&OBJC_CLASS___NSMutableData, "data"));
    -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", v6);
    objc_release(v6);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
    -[NSMutableData setType:](v4, "setType:", 1);
    v5 = 0;
  }
  objc_release(v4);
  mitmSSLRef = self->mitmSSLRef;
  do
  {
    v8 = OpenSSLRead(mitmSSLRef, (__int64)v26, 4096, &v25);
    if ( v25 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
      objc_release(v9);
      if ( v9 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
        -[DLWHTTP2MitmSession inputClientBytes:length:](v10, "inputClientBytes:length:", v26, v25);
LABEL_10:
        objc_release(v10);
        goto LABEL_11;
      }
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
      -[NSMutableData appendBytes:length:](v11, "appendBytes:length:", v26, v25);
      objc_release(v11);
      if ( byte_100804E10 == 1 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWHTTP2MitmSession log:format:](
          v10,
          "log:format:",
          3,
          CFSTR("tcp stream <%@> mitm ssl request => %.*s"),
          v12,
          -[DLWScriptStream HTTPASCIILength:length:](self, "HTTPASCIILength:length:", v26, v25),
          v26);
        objc_release(v12);
        goto LABEL_10;
      }
    }
LABEL_11:
    if ( v8 )
      break;
    mitmSSLRef = self->mitmSSLRef;
  }
  while ( mitmSSLRef );
  v13 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
  objc_release(v13);
  if ( v13 )
    goto LABEL_19;
  v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
  v15 = -[NSMutableData length](v14, "length");
  objc_release(v14);
  v16 = (void *)(v15 - v5);
  if ( v15 == v5 )
  {
    v17 = 0;
  }
  else
  {
    v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
    v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
    v17 = -[DLWHTTPParser parseBytes:length:](
            v18,
            "parseBytes:length:",
            &v5[(_QWORD)-[NSMutableData bytes](objc_retainAutorelease(v19), "bytes")],
            v16);
    objc_release(v19);
    objc_release(v18);
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 4) != 0 || v17 == v16 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x2000000);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
    objc_release(v20);
    if ( !v20 )
    {
      v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      -[DLWScriptStream setDomain:](self, "setDomain:", v21);
      objc_release(v21);
      -[DLWScriptStream setIsAliasName:](self, "setIsAliasName:", 0);
    }
    v23[0] = _NSConcreteStackBlock;
    v23[1] = 3254779904LL;
    v23[2] = sub_10017E720;
    v23[3] = &unk_10071D0F8;
    v24 = objc_retain(self);
    v22 = objc_retain(v24);
    objc_msgSend(v22, "asyncMatchRuleWithBlock:", v23);
    objc_release(v24);
    objc_release(v22);
  }
  else
  {
LABEL_19:
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
  }
}
