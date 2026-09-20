// -[DLWProxyStream socket:didReadData:withTag:] @ 0x100196140
void __cdecl -[DLWProxyStream socket:didReadData:withTag:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  id v9; // x20
  DLWLogger *v10; // x22
  NSNumber *v11; // x21
  DLWHTTPParser *v12; // x22
  DLWProxyStream *v13; // x0
  __int64 v14; // x2
  DLWLogger *v15; // x23
  NSNumber *v16; // x24
  DLWChainSocket *v17; // x23
  DLWChainSocket *v18; // x23
  DLWHTTP2MitmSession *v19; // x23
  OS_dispatch_queue *v20; // x24
  NSNumber *v21; // x25
  DLWHTTP2MitmSession *v22; // x23
  DLWHTTP2MitmSession *v23; // x23
  DLWHTTP2MitmSession *v24; // x23
  DLWHTTP2MitmSession *v25; // x22
  DLWHTTP2MitmSession *v26; // x22
  unsigned __int8 v27; // w22
  unsigned int v28; // w0
  DLWHTTPParser *v29; // x22
  DLWHTTPParser *v30; // x22
  void *v31; // x22
  DLWHTTPParser *v32; // x23
  void *v33; // x22
  DLWLogger *v34; // x23
  NSNumber *v35; // x24
  void *v36; // x23
  unsigned int v37; // w0
  unsigned __int64 v38; // x2
  DLWHTTPParser *v39; // x22
  void *v40; // x23

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( (-[DLWBaseStream flags](self, "flags") & 0x4000) != 0 )
  {
    if ( byte_100804E10 != 1 )
      goto LABEL_57;
    v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v10, "log:format:", 3, CFSTR("proxy stream <%@> reject drop proxy request"), v11);
    objc_release(v11);
LABEL_10:
    objc_release(v10);
    goto LABEL_57;
  }
  if ( a5 <= -11 )
  {
    if ( a5 > -17 )
    {
      if ( a5 == -16 )
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
        v25 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
        objc_release(v25);
        if ( !v25 )
          goto LABEL_57;
        v26 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
        -[DLWHTTP2MitmSession inputClientData:](v26, "inputClientData:", v9);
        objc_release(v26);
        v13 = self;
        v14 = -16;
LABEL_48:
        -[DLWProxyStream readLocalDataWithTag:maxLength:](v13, "readLocalDataWithTag:maxLength:", v14, 2048);
        goto LABEL_57;
      }
      if ( a5 != -11 )
        goto LABEL_57;
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
      if ( objc_msgSend(v9, "length") )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
        -[DLWHTTPParser parseData:](v12, "parseData:", v9);
        objc_release(v12);
      }
      if ( (-[DLWBaseStream flags](self, "flags") & 4) == 0 )
      {
        -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v9);
LABEL_21:
        v13 = self;
        v14 = -11;
        goto LABEL_48;
      }
LABEL_41:
      -[DLWProxyStream parsePipelineRequestWithData:](self, "parsePipelineRequestWithData:", v9);
      goto LABEL_57;
    }
    if ( a5 == -19 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
      -[DLWProxyStream socks5AuthWithData:](self, "socks5AuthWithData:", v9);
      goto LABEL_57;
    }
    if ( a5 != -17 )
      goto LABEL_57;
    goto LABEL_43;
  }
  if ( a5 > -5 )
  {
    if ( a5 != -4 )
    {
      if ( a5 == -3 )
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
        -[DLWProxyStream parseSocks5ConnectData:](self, "parseSocks5ConnectData:", v9);
      }
      else if ( a5 == -1 )
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
        -[DLWProxyStream parseOpenData:](self, "parseOpenData:", v9);
      }
      goto LABEL_57;
    }
    v27 = (unsigned __int8)-[DLWBaseStream flags](self, "flags");
    v28 = -[DLWBaseStream flags](self, "flags");
    if ( (v27 & 0x10) != 0 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", v28 & 0xFFFFFFBF);
      v38 = -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF;
    }
    else
    {
      if ( (v28 & 0x40) != 0
        && (-[DLWBaseStream flags](self, "flags") & 8) != 0
        && (-[DLWBaseStream flags](self, "flags") & 0x1800) != 0 )
      {
        -[DLWProxyStream updateRequestInfo](self, "updateRequestInfo");
        v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
        -[DLWHTTPParser setType:](v29, "setType:", 1);
        objc_release(v29);
        if ( objc_msgSend(v9, "length") )
        {
          v30 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
          -[DLWHTTPParser parseData:](v30, "parseData:", v9);
          objc_release(v30);
        }
        if ( (-[DLWBaseStream flags](self, "flags") & 4) == 0 )
        {
          v31 = objc_msgSend(v9, "mutableCopy");
          -[DLWScriptStream setPendingData:](self, "setPendingData:", v31);
          objc_release(v31);
          goto LABEL_21;
        }
        goto LABEL_41;
      }
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFBF);
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
      if ( (-[DLWBaseStream flags](self, "flags") & 0x1800) == 0
        || (v39 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser")),
            v40 = -[DLWHTTPParser parseData:](v39, "parseData:", v9),
            objc_release(v39),
            v40 == objc_msgSend(v9, "length")) )
      {
LABEL_56:
        -[DLWProxyStream parseLocalData:](self, "parseLocalData:", v9);
        goto LABEL_57;
      }
      v38 = -[DLWBaseStream flags](self, "flags") | 0x20000000;
    }
    -[DLWBaseStream setFlags:](self, "setFlags:", v38);
    goto LABEL_56;
  }
  if ( a5 == -10 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
    -[DLWProxyStream parseHTTPOpenData:](self, "parseHTTPOpenData:", v9);
    goto LABEL_57;
  }
  if ( a5 == -9 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "ALPN"));
    if ( ((unsigned int)-[DLWLogger isEqualToString:](v10, "isEqualToString:", CFSTR("h2")) & 1) != 0 )
    {
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v15,
          "log:format:",
          3,
          CFSTR("proxy stream <%@> ALPN negotiated: h2, creating HTTP/2 session"),
          v16);
        objc_release(v16);
        objc_release(v15);
      }
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket setDelegate:](v17, "setDelegate:", 0);
      objc_release(v17);
      v18 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      -[DLWChainSocket teardown](v18, "teardown");
      objc_release(v18);
      -[DLWBaseStream setRemote:](self, "setRemote:", 0);
      v19 = objc_alloc(&OBJC_CLASS___DLWHTTP2MitmSession);
      v20 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v22 = -[DLWHTTP2MitmSession initWithDelegate:queue:uuid:](v19, "initWithDelegate:queue:uuid:", self, v20, v21);
      -[DLWProxyStream setHttp2Session:](self, "setHttp2Session:", v22);
      objc_release(v22);
      objc_release(v21);
      objc_release(v20);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession start](v23, "start");
      objc_release(v23);
      v24 = objc_retainAutoreleasedReturnValue(-[DLWProxyStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession inputClientData:](v24, "inputClientData:", v9);
      objc_release(v24);
      -[DLWProxyStream readLocalDataWithTag:maxLength:](self, "readLocalDataWithTag:maxLength:", -16, 2048);
      goto LABEL_10;
    }
    objc_release(v10);
LABEL_43:
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
    v32 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
    v33 = -[DLWHTTPParser parseData:](v32, "parseData:", v9);
    objc_release(v32);
    if ( byte_100804E10 == 1 )
    {
      v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v35 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v34,
        "log:format:",
        3,
        CFSTR("proxy stream <%@> mitm ssl request => %.*s"),
        v35,
        -[DLWScriptStream HTTPASCIILength:length:](
          self,
          "HTTPASCIILength:length:",
          objc_msgSend(objc_retainAutorelease(v9), "bytes"),
          objc_msgSend(v9, "length")),
        objc_msgSend(objc_retainAutorelease(v9), "bytes"));
      objc_release(v35);
      objc_release(v34);
    }
    v36 = objc_msgSend(v9, "length");
    v37 = -[DLWBaseStream flags](self, "flags");
    if ( v33 == v36 )
    {
      if ( (v37 & 4) == 0 )
      {
        -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v9);
        v13 = self;
        v14 = -17;
        goto LABEL_48;
      }
    }
    else
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", v37 | 0x10);
    }
    -[DLWProxyStream lookupWithPendingData:](self, "lookupWithPendingData:", v9);
  }
LABEL_57:
  objc_release(v9);
  objc_release(v8);
}
