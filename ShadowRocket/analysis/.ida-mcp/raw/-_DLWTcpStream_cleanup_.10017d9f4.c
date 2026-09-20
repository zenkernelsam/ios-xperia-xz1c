// -[DLWTcpStream cleanup] @ 0x10017d9f4
void __cdecl -[DLWTcpStream cleanup](DLWTcpStream *self, SEL a2)
{
  OpenSSLContext *mitmSSLRef; // x0
  DLWHTTP2MitmSession *v4; // x20
  DLWHTTP2MitmSession *v5; // x20
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  if ( !-[DLWTcpStream teardownComplete](self, "teardownComplete") )
  {
    -[DLWTcpStream setTeardownComplete:](self, "setTeardownComplete:", 1);
    -[DLWTcpStream detachWeakReferences](self, "detachWeakReferences");
    -[DLWTcpStream detachAndClosePCB](self, "detachAndClosePCB");
    -[DLWBaseStream teardown:](self, "teardown:", 1);
    mitmSSLRef = self->mitmSSLRef;
    if ( mitmSSLRef )
    {
      OpenSSLSetConnection((__int64)mitmSSLRef, 0);
      OpenSSLFree(&self->mitmSSLRef->var0);
      self->mitmSSLRef = 0;
    }
    -[DLWTcpStream cancelTimer](self, "cancelTimer");
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
    objc_release(v4);
    if ( v4 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
      -[DLWHTTP2MitmSession close](v5, "close");
      objc_release(v5);
      -[DLWTcpStream setHttp2Session:](self, "setHttp2Session:", 0);
    }
    v6.receiver = self;
    v6.super_class = (Class)&OBJC_CLASS___DLWTcpStream;
    -[DLWScriptStream cleanup](&v6, "cleanup");
  }
}
