// -[DLWChainTransport startTLSIfNeeded] @ 0x10002bb38
bool __cdecl -[DLWChainTransport startTLSIfNeeded](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v3; // x20
  unsigned __int8 v4; // w21
  NSDictionary *v6; // x20
  NSUInteger v7; // x21
  id v8; // x20
  __int64 v9; // x21
  id v10; // x21
  id v11; // x22
  id v12; // x20
  bool v13; // w19

  if ( -[DLWChainTransport tlsStarted](self, "tlsStarted") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v4 = (unsigned __int8)-[DLWBackend backendHandshake](v3, "backendHandshake");
    objc_release(v3);
    if ( (v4 & 1) == 0 )
    {
      -[DLWChainTransport readRawDataWithTag:](self, "readRawDataWithTag:", 0);
      return 0;
    }
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport targetTLSSettings](self, "targetTLSSettings"));
    v7 = -[NSDictionary count](v6, "count");
    objc_release(v6);
    if ( !v7 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](self, "socketDelegate"));
      v9 = (unsigned __int8)objc_opt_respondsToSelector(v8, "tlsSettingsForTcpSocket:");
      objc_release(v8);
      if ( (v9 & 1) != 0 )
      {
        v10 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socketDelegate](self, "socketDelegate"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport callbackTcpSocket](self, "callbackTcpSocket"));
        v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "tlsSettingsForTcpSocket:", v11));
        objc_release(v11);
        objc_release(v10);
        if ( objc_msgSend(v12, "count") )
        {
          v13 = -[DLWChainTransport startTLS:](self, "startTLS:", v12);
          objc_release(v12);
          return v13;
        }
        objc_release(v12);
      }
    }
  }
  return 1;
}
