// -[DLWChainSocket socketDidConnect] @ 0x100084f50 size=0x1e8
void __cdecl -[DLWChainSocket socketDidConnect](DLWChainSocket *self, SEL a2)
{
  DLWChainTransport *v3; // x20
  DLWChainTransport *v4; // x20
  DLWChainTransport *v5; // x19
  NSString *v6; // x20
  NSData *v7; // x21
  NSData *v8; // x22
  NSString *v9; // x21
  DLWTcpSocket *v10; // x21
  DLWTcpSocketDelegate *v11; // x22
  DLWTcpSocketDelegate *v12; // x21
  DLWTcpSocket *v13; // x22
  id v14; // [xsp+0h] [xbp-30h] BYREF
  unsigned __int16 v15; // [xsp+Eh] [xbp-22h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  objc_release(v3);
  if ( v3 )
  {
    -[DLWChainSocket setLastRemoteAddress:](self, "setLastRemoteAddress:", 0);
    -[DLWChainSocket setLastRemoteHost:](self, "setLastRemoteHost:", 0);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport activate](v4, "activate");
    objc_release(v4);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport socketDidConnectOrSecure](v5, "socketDidConnectOrSecure");
    objc_release(v5);
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteHost](self, "lastRemoteHost"));
    v15 = -[DLWChainSocket lastRemotePort](self, "lastRemotePort");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteAddress](self, "lastRemoteAddress"));
    objc_release(v7);
    if ( v7 )
    {
      v14 = v6;
      v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastRemoteAddress](self, "lastRemoteAddress"));
      +[GCDAsyncSocket getHost:port:fromAddress:](
        &OBJC_CLASS___GCDAsyncSocket,
        "getHost:port:fromAddress:",
        &v14,
        &v15,
        v8);
      v9 = (NSString *)objc_retain(v14);
      objc_release(v6);
      objc_release(v8);
      v6 = v9;
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
    -[DLWTcpSocket synchronouslySetDelegate:](v10, "synchronouslySetDelegate:", v11);
    objc_release(v11);
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocketDelegate tcpSocket:didConnectToHost:port:](v12, "tcpSocket:didConnectToHost:port:", v13, v6, v15);
    objc_release(v13);
    objc_release(v12);
    -[DLWChainSocket setLastRemoteAddress:](self, "setLastRemoteAddress:", 0);
    -[DLWChainSocket setLastRemoteHost:](self, "setLastRemoteHost:", 0);
    objc_release(v6);
  }
}