// -[DLWChainSocket setDelegate:] @ 0x100081f5c size=0x94
void __cdecl -[DLWChainSocket setDelegate:](DLWChainSocket *self, SEL a2, id a3)
{
  DLWChainSocket *v4; // x20
  DLWChainTransport *v5; // x21
  DLWChainSocket *v6; // x22
  DLWTcpSocket *v7; // x19

  v4 = (DLWChainSocket *)objc_retain(a3);
  -[DLWChainSocket setLastDelegate:](self, "setLastDelegate:", v4);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  if ( ((v4 != 0) & -[DLWChainTransport isActive](v5, "isActive")) != 0 )
    v6 = self;
  else
    v6 = v4;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  -[DLWTcpSocket setDelegate:](v7, "setDelegate:", v6);
  objc_release(v4);
  objc_release(v7);
  objc_release(v5);
}