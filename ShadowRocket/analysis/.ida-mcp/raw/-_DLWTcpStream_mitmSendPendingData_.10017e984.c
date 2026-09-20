// -[DLWTcpStream mitmSendPendingData] @ 0x10017e984
void __cdecl -[DLWTcpStream mitmSendPendingData](DLWTcpStream *self, SEL a2)
{
  char v3; // w24
  char v4; // w27
  OpenSSLContext *mitmSSLRef; // x0
  int v6; // w20
  DLWHTTP2MitmSession *v7; // x21
  DLWHTTP2MitmSession *v8; // x21
  DLWHTTPParser *v9; // x23
  void *v10; // x22
  NSMutableData *v11; // x22
  NSMutableData *v12; // x22
  __int64 v13; // [xsp+0h] [xbp-1060h] BYREF
  _BYTE v14[4096]; // [xsp+8h] [xbp-1058h] BYREF

  v3 = 0;
  v4 = 0;
  mitmSSLRef = self->mitmSSLRef;
  while ( 1 )
  {
    v6 = OpenSSLRead(mitmSSLRef, (__int64)v14, 4096, &v13);
    if ( !v13 )
      goto LABEL_6;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
    objc_release(v7);
    if ( v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession inputClientBytes:length:](v8, "inputClientBytes:length:", v14, v13);
      v3 = 1;
      goto LABEL_5;
    }
    v8 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v14, v13));
    if ( (-[DLWBaseStream flags](self, "flags") & 0x10) != 0 )
    {
      v10 = 0;
    }
    else
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
      v10 = -[DLWHTTPParser parseData:](v9, "parseData:", v8);
      objc_release(v9);
    }
    if ( -[DLWTcpStream pipeline](self, "pipeline") == 1 && v10 == -[DLWHTTP2MitmSession length](v8, "length") )
    {
      if ( (-[DLWBaseStream flags](self, "flags") & 4) != 0 )
      {
        -[DLWTcpStream setPipeline:](self, "setPipeline:", 2);
        -[DLWTcpStream parsePipelineRequestWithData:](self, "parsePipelineRequestWithData:", v8);
        v4 = 0;
      }
      else
      {
        v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
        objc_release(v11);
        if ( v11 )
        {
          v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
          -[NSMutableData appendData:](v12, "appendData:", v8);
        }
        else
        {
          v12 = (NSMutableData *)-[DLWHTTP2MitmSession mutableCopy](v8, "mutableCopy");
          -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", v12);
        }
        objc_release(v12);
        v4 = 1;
      }
      goto LABEL_5;
    }
    if ( !-[DLWScriptStream isRequestScriptEnabled](self, "isRequestScriptEnabled") )
    {
      if ( -[DLWScriptStream isRequestHeaderRequired](self, "isRequestHeaderRequired") )
        -[DLWScriptStream scriptRequestHeaderWithData:](self, "scriptRequestHeaderWithData:", v8);
      -[DLWTcpStream writeRemoteWithData:](self, "writeRemoteWithData:", v8);
      goto LABEL_5;
    }
    -[DLWScriptStream scriptStreamWriteRemoteWithData:](self, "scriptStreamWriteRemoteWithData:", v8);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x20000000) != 0 )
      break;
LABEL_5:
    objc_release(v8);
LABEL_6:
    if ( !v6 )
    {
      mitmSSLRef = self->mitmSSLRef;
      if ( mitmSSLRef )
        continue;
    }
    goto LABEL_26;
  }
  objc_release(v8);
LABEL_26:
  if ( (v3 & 1) == 0 && (v4 & 1) != 0 )
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
}
