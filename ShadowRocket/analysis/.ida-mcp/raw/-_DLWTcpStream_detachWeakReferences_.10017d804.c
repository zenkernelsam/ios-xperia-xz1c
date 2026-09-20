// -[DLWTcpStream detachWeakReferences] @ 0x10017d804
void __cdecl -[DLWTcpStream detachWeakReferences](DLWTcpStream *self, SEL a2)
{
  DLWChainSocket *v3; // x20
  DLWBackend *v4; // x20
  DLWHTTP2MitmSession *v5; // x19
  objc_super v6; // [xsp+0h] [xbp-20h] BYREF

  v6.receiver = self;
  v6.super_class = (Class)&OBJC_CLASS___DLWTcpStream;
  -[DLWScriptStream detachWeakReferences](&v6, "detachWeakReferences");
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket setDelegate:](v3, "setDelegate:", 0);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  -[DLWBackend setDelegate:](v4, "setDelegate:", 0);
  objc_release(v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream http2Session](self, "http2Session"));
  -[DLWHTTP2MitmSession setDelegate:](v5, "setDelegate:", 0);
  objc_release(v5);
}
