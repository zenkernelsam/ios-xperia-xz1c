// -[DLWChainSocket closeSocket] @ 0x1000826c0 size=0x140
void __cdecl -[DLWChainSocket closeSocket](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v3; // x21
  DLWTcpSocketDelegate *v4; // x20
  DLWTcpSocket *v5; // x21
  DLWTcpSocket *v6; // x21
  DLWTcpSocket *v7; // x22
  id v8; // x21
  NSMutableDictionary *v9; // x22
  DLWTcpSocket *v10; // x22
  DLWChainTransport *v11; // x22

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v3, "delegate"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setDelegate:](v5, "setDelegate:", 0);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket disconnect](v6, "disconnect");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket userData](v7, "userData"));
  objc_release(v7);
  if ( v8 )
  {
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket sockets](self, "sockets"));
    -[NSMutableDictionary removeObjectForKey:](v9, "removeObjectForKey:", v8);
    objc_release(v9);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setDelegate:](v10, "setDelegate:", v4);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  -[DLWChainTransport teardown](v11, "teardown");
  objc_release(v11);
  -[DLWChainSocket setChainTransport:](self, "setChainTransport:", 0);
  objc_release(v8);
  objc_release(v4);
}