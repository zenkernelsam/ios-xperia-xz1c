// -[DLWChainSocket tcpSocketDidSecure:] @ 0x100085138 size=0xbc
void __cdecl -[DLWChainSocket tcpSocketDidSecure:](DLWChainSocket *self, SEL a2, id a3)
{
  DLWChainTransport *v4; // x20
  unsigned int v5; // w21
  DLWChainTransport *v6; // x19
  DLWTcpSocket *v7; // x20
  DLWTcpSocketDelegate *v8; // x21

  v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport", a3));
  v5 = -[DLWChainTransport isActive](v4, "isActive");
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
    -[DLWChainTransport socketDidConnectOrSecure](v6, "socketDidConnectOrSecure");
    objc_release(v6);
  }
  else
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
    -[DLWTcpSocket synchronouslySetDelegate:](v7, "synchronouslySetDelegate:", v8);
    objc_release(v8);
    objc_release(v7);
    -[DLWChainSocket socketDidConnect](self, "socketDidConnect");
  }
}