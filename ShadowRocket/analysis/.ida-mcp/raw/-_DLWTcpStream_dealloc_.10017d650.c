// -[DLWTcpStream dealloc] @ 0x10017d650
void __cdecl -[DLWTcpStream dealloc](DLWTcpStream *self, SEL a2)
{
  NSNumber *v3; // x21
  DLWScriptMessage *v4; // x22
  DLWHTTP2MitmSession *v5; // x23
  DLWChainSocket *v6; // x25
  DLWBackend *v7; // x26
  _BOOL8 v8; // [xsp+50h] [xbp-70h]
  DLWLogger *v9; // [xsp+58h] [xbp-68h]
  objc_super v10; // [xsp+60h] [xbp-60h] BYREF

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x100);
  if ( !-[DLWTcpStream teardownComplete](self, "teardownComplete") && byte_100804E10 == 1 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v8 = -[DLWTcpStream matchTimerActive](self, "matchTimerActive");
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingMessage](self, "pendingMessage"));
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWLogger log:format:](
      v9,
      "log:format:",
      0,
      CFSTR("tcp stream <%@> dealloc before teardown timer=%d pendingMessage=%d http2Session=%d remote=%d backend=%d mitm=%d flags=0x%x"),
      v3,
      v8,
      v4 != 0,
      v5 != 0,
      v6 != 0,
      v7 != 0,
      self->mitmSSLRef != 0,
      -[DLWBaseStream flags](self, "flags"));
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
    objc_release(v4);
    objc_release(v3);
    objc_release(v9);
  }
  v10.receiver = self;
  v10.super_class = (Class)&OBJC_CLASS___DLWTcpStream;
  -[DLWScriptStream dealloc](&v10, "dealloc");
}
