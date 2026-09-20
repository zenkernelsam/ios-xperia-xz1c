// -[DLWVmessBackend backendHandshake] @ 0x1000d01e8 size=0x544
bool __cdecl -[DLWVmessBackend backendHandshake](DLWVmessBackend *self, SEL a2)
{
  unsigned int v3; // w20
  unsigned __int8 v4; // w0
  DLWLogger *v5; // x20
  const char *v6; // x23
  DLWServer *v7; // x21
  NSString *v8; // x22
  DLWWSBackend *v10; // x20
  unsigned int v11; // w21
  DLWWSBackend *v12; // x20
  int v13; // w21
  DLWServer *v14; // x21
  DLWWSBackend *v15; // x20
  DLWWSBackend *v16; // x21
  DLWLogger *v17; // x22
  const char *v18; // x25
  DLWServer *v19; // x23
  NSString *v20; // x24
  unsigned int v21; // w0
  const char *v22; // x8
  DLWWSBackend *v23; // x19
  DLWLogger *v24; // x20
  const char *v25; // x23
  DLWServer *v26; // x21
  NSString *v27; // x22
  DLWLogger *v28; // x20
  const char *v29; // x23
  DLWServer *v30; // x21
  NSString *v31; // x22
  DLWWSBackend *v32; // x19
  DLWWSBackend *v33; // x0
  DLWLogger *v34; // x21
  const char *v35; // x24
  DLWServer *v36; // x22
  NSString *v37; // x23

  if ( (-[DLWBackend flags](self, "flags") & 0x100) == 0 )
  {
    if ( (-[DLWBackend flags](self, "flags") & 2) != 0 )
      return 1;
    if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 )
      return -[DLWVmessBackend backendWriteRequest](self, "backendWriteRequest");
    if ( (-[DLWBackend flags](self, "flags") & 0x20) != 0 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
      v11 = -[DLWWSBackend headerReceived](v10, "headerReceived");
      objc_release(v10);
      if ( !v11 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
        v13 = -[DLWWSBackend headerSent](v12, "headerSent");
        objc_release(v12);
        if ( (v13 & 1) == 0 )
        {
          if ( (-[DLWBackend flags](self, "flags") & 0x800000) != 0 )
          {
            if ( byte_100804E10 == 1 )
            {
              v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
                v29 = "vless";
              else
                v29 = "vmess";
              v30 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
              v31 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v30, "uuid"));
              -[DLWLogger log:format:](v28, "log:format:", 3, CFSTR("backend %s <%@> send websocket header"), v29, v31);
              objc_release(v31);
              objc_release(v30);
              objc_release(v28);
            }
            v32 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
            -[DLWWSBackend websocketWriteHandshake](v32, "websocketWriteHandshake");
            v33 = v32;
          }
          else
          {
            v14 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
            v15 = (DLWWSBackend *)objc_retainAutoreleasedReturnValue(-[DLWServer ws_earlyData](v14, "ws_earlyData"));
            objc_release(v14);
            if ( (unsigned int)-[DLWWSBackend via](v15, "via") )
            {
              v16 = (DLWWSBackend *)objc_retainAutoreleasedReturnValue(
                                      -[DLWVmessBackend earlyDataToStringWithMaxLength:](
                                        self,
                                        "earlyDataToStringWithMaxLength:",
                                        -[DLWWSBackend length](v15, "length")));
              if ( byte_100804E10 == 1 )
              {
                v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
                  v18 = "vless";
                else
                  v18 = "vmess";
                v19 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
                v20 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v19, "uuid"));
                v21 = (unsigned int)-[DLWWSBackend via](v15, "via");
                v22 = "header";
                if ( v21 == 1 )
                  v22 = "path";
                -[DLWLogger log:format:](
                  v17,
                  "log:format:",
                  3,
                  CFSTR("backend %s <%@> send websocket header with early data as %s"),
                  v18,
                  v20,
                  v22);
                objc_release(v20);
                objc_release(v19);
                objc_release(v17);
              }
              v23 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
              -[DLWWSBackend websocketWriteHandshakeWithString:](v23, "websocketWriteHandshakeWithString:", v16);
              objc_release(v23);
            }
            else
            {
              if ( byte_100804E10 == 1 )
              {
                v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
                  v35 = "vless";
                else
                  v35 = "vmess";
                v36 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
                v37 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v36, "uuid"));
                -[DLWLogger log:format:](
                  v34,
                  "log:format:",
                  3,
                  CFSTR("backend %s <%@> send websocket header"),
                  v35,
                  v37);
                objc_release(v37);
                objc_release(v36);
                objc_release(v34);
              }
              v16 = objc_retainAutoreleasedReturnValue(-[DLWVmessBackend backend](self, "backend"));
              -[DLWWSBackend websocketWriteHandshake](v16, "websocketWriteHandshake");
            }
            objc_release(v16);
            v33 = v15;
          }
          objc_release(v33);
        }
        return 0;
      }
    }
    else
    {
      v3 = -[DLWBackend flags](self, "flags");
      v4 = (unsigned __int8)-[DLWBackend flags](self, "flags");
      if ( (v3 & 0x40000) == 0 )
      {
        if ( (v4 & 0x10) != 0 && byte_100804E10 == 1 )
        {
          v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
            v6 = "vless";
          else
            v6 = "vmess";
          v7 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v8 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v7, "uuid"));
          -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("backend %s <%@> send http header"), v6, v8);
          objc_release(v8);
          objc_release(v7);
          objc_release(v5);
        }
        return -[DLWVmessBackend backendWriteRequest](self, "backendWriteRequest");
      }
      if ( (v4 & 8) == 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          if ( ((unsigned __int8)-[DLWBackend flags](self, "flags") & 0x40) != 0 )
            v25 = "vless";
          else
            v25 = "vmess";
          v26 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
          v27 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v26, "uuid"));
          -[DLWLogger log:format:](v24, "log:format:", 3, CFSTR("backend %s <%@> send http upgrade header"), v25, v27);
          objc_release(v27);
          objc_release(v26);
          objc_release(v24);
        }
        -[DLWBackend setFlags:](self, "setFlags:", -[DLWBackend flags](self, "flags") | 8);
        -[DLWBackend httpRequstWrap:](self, "httpRequstWrap:", 0);
        return 0;
      }
    }
    return -[DLWVmessBackend backendWriteRequest](self, "backendWriteRequest");
  }
  return 0;
}