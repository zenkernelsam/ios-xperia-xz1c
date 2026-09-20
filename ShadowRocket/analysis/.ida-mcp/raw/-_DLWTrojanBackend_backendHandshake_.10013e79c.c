// -[DLWTrojanBackend backendHandshake] @ 0x10013e79c size=0x3ac
bool __cdecl -[DLWTrojanBackend backendHandshake](DLWTrojanBackend *self, SEL a2)
{
  DLWServer *v3; // x20
  unsigned int v4; // w21
  unsigned int v5; // w0
  char v6; // w20
  DLWServer *v7; // x21
  id v8; // x0
  bool v9; // w19
  unsigned __int8 v10; // w0
  const __CFString *v11; // x20
  id v12; // x20
  DLWLogger *v13; // x20
  DLWServer *v14; // x21
  NSString *v15; // x22
  DLWWSBackend *v16; // x20
  unsigned int v17; // w21
  DLWLogger *v18; // x21
  DLWServer *v19; // x22
  NSString *v20; // x23
  DLWBackendDelegate *v21; // x21
  DLWWSBackend *v23; // x20
  int v24; // w21
  DLWLogger *v25; // x20
  DLWServer *v26; // x21
  NSString *v27; // x22
  DLWWSBackend *v28; // x19

  if ( (-[DLWBackend flags](self, "flags") & 1) == 0 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v4 = -[DLWServer supportsMux](v3, "supportsMux");
    objc_release(v3);
    v5 = -[DLWBackend flags](self, "flags");
    v6 = v5;
    if ( v4 )
    {
      -[DLWBackend setFlags:](self, "setFlags:", v5 | 1);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      if ( -[DLWServer mux](v7, "mux") )
        v8 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend generateMuxData](self, "generateMuxData"));
      else
        v8 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend generateAuthData](self, "generateAuthData"));
      v12 = v8;
      objc_release(v7);
      goto LABEL_24;
    }
    v10 = (unsigned __int8)-[DLWBackend flags](self, "flags");
    if ( (v6 & 0x20) != 0 )
    {
      if ( (v10 & 0x80) != 0 )
      {
        if ( (byte_100804E10 & 1) != 0 )
        {
          v11 = CFSTR("backend trojan <%@> send handshake via http upgrade");
          goto LABEL_22;
        }
        goto LABEL_23;
      }
      if ( (-[DLWBackend flags](self, "flags") & 0x40) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v15 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v14, "uuid"));
          -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("backend trojan <%@> send http upgrade header"), v15);
          objc_release(v15);
          objc_release(v14);
          objc_release(v13);
        }
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 0x40);
        -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", 0);
      }
    }
    else
    {
      if ( (v10 & 2) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v11 = CFSTR("backend trojan <%@> send halo handshake");
LABEL_22:
          v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v19, "uuid"));
          -[DLWLogger log:format:](v18, "log:format:", 3, v11, v20);
          objc_release(v20);
          objc_release(v19);
          objc_release(v18);
          goto LABEL_23;
        }
        goto LABEL_23;
      }
      v16 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
      v17 = -[DLWWSBackend headerReceived](v16, "headerReceived");
      objc_release(v16);
      if ( v17 )
      {
        if ( (byte_100804E10 & 1) != 0 )
        {
          v11 = CFSTR("backend trojan <%@> send handshake via websocket");
          goto LABEL_22;
        }
LABEL_23:
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 1);
        v12 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend generateAuthData](self, "generateAuthData"));
LABEL_24:
        v21 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
        v9 = 1;
        -[DLWBackendDelegate writeProxyWithData:startWriting:](v21, "writeProxyWithData:startWriting:", v12, 1);
        objc_release(v21);
        objc_release(v12);
        return v9;
      }
      v23 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
      v24 = -[DLWWSBackend headerSent](v23, "headerSent");
      objc_release(v23);
      if ( (v24 & 1) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v27 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v26, "uuid"));
          -[DLWLogger log:format:](v25, "log:format:", 3, CFSTR("backend trojan <%@> send websocket handshake"), v27);
          objc_release(v27);
          objc_release(v26);
          objc_release(v25);
        }
        v28 = objc_retainAutoreleasedReturnValue(-[DLWTrojanBackend backend](self, "backend"));
        -[DLWWSBackend websocketWriteHandshake](v28, "websocketWriteHandshake");
        objc_release(v28);
      }
    }
    return 0;
  }
  return 1;
}