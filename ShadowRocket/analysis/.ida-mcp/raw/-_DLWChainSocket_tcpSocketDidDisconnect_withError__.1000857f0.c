// -[DLWChainSocket tcpSocketDidDisconnect:withError:] @ 0x1000857f0 size=0x14c
void __cdecl -[DLWChainSocket tcpSocketDidDisconnect:withError:](DLWChainSocket *self, SEL a2, id a3, id a4)
{
  id v5; // x20
  DLWChainTransport *v6; // x21
  DLWChainTransport *v7; // x21
  DLWTcpSocket *v8; // x21
  DLWTcpSocketDelegate *v9; // x22
  DLWTcpSocket *v10; // x21
  DLWTcpSocketDelegate *v11; // x22
  DLWTcpSocket *v12; // x23

  v5 = objc_retain(a4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  objc_release(v6);
  if ( v6 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport socketDidDisconnectWithError:](v7, "socketDidDisconnectWithError:", v5);
    objc_release(v5);
    objc_release(v7);
    -[DLWChainSocket setChainTransport:](self, "setChainTransport:", 0);
  }
  else
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
    -[DLWTcpSocket synchronouslySetDelegate:](v8, "synchronouslySetDelegate:", v9);
    objc_release(v9);
    objc_release(v8);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocket delegate](v10, "delegate"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    -[DLWTcpSocketDelegate tcpSocketDidDisconnect:withError:](v11, "tcpSocketDidDisconnect:withError:", v12, v5);
    objc_release(v5);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
    -[DLWChainSocket setLastRemoteAddress:](self, "setLastRemoteAddress:", 0);
  }
}