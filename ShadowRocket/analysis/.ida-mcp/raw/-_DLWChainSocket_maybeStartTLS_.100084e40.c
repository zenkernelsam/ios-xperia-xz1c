// -[DLWChainSocket maybeStartTLS] @ 0x100084e40 size=0x110
void __cdecl -[DLWChainSocket maybeStartTLS](DLWChainSocket *self, SEL a2)
{
  DLWChainTransport *v3; // x20
  DLWTcpSocketDelegate *v4; // x20
  char v5; // w21
  DLWTcpSocketDelegate *v6; // x21
  DLWTcpSocket *v7; // x22
  void *v8; // x20
  DLWTcpSocket *v9; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket chainTransport](self, "chainTransport"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
    v5 = objc_opt_respondsToSelector(v4, "tlsSettingsForTcpSocket:");
    objc_release(v4);
    if ( (v5 & 1) != 0 )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket lastDelegate](self, "lastDelegate"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpSocketDelegate tlsSettingsForTcpSocket:](v6, "tlsSettingsForTcpSocket:", v7));
      objc_release(v7);
      objc_release(v6);
      if ( v8 && objc_msgSend(v8, "count") )
      {
        v9 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
        -[DLWTcpSocket startTLS:](v9, "startTLS:", v8);
        objc_release(v9);
        objc_release(v8);
        return;
      }
      objc_release(v8);
    }
  }
  -[DLWChainSocket socketDidConnect](self, "socketDidConnect");
}