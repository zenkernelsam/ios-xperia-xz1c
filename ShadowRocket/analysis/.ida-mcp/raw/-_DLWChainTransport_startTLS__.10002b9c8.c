// -[DLWChainTransport startTLS:] @ 0x10002b9c8
bool __cdecl -[DLWChainTransport startTLS:](DLWChainTransport *self, SEL a2, id a3)
{
  id v4; // x19
  NSDictionary *v5; // x21
  NSUInteger v6; // x22
  DLWChainBackend *v7; // x21
  DLWBackend *v8; // x22
  DLWChainBackend *v9; // x21
  DLWBackend *v10; // x21
  NSString *v11; // x22
  DLWBackend *v12; // x21
  unsigned __int8 v13; // w20

  v4 = objc_retain(a3);
  if ( -[DLWChainTransport isActive](self, "isActive") && objc_msgSend(v4, "count") )
  {
    if ( !-[DLWChainTransport tlsStarted](self, "tlsStarted") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport targetTLSSettings](self, "targetTLSSettings"));
      v6 = -[NSDictionary count](v5, "count");
      objc_release(v5);
      if ( !v6 )
      {
        -[DLWChainTransport setTlsStarted:](self, "setTlsStarted:", 1);
        -[DLWChainTransport setTargetTLSSettings:](self, "setTargetTLSSettings:", v4);
        v7 = objc_alloc(&OBJC_CLASS___DLWChainBackend);
        v8 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
        v9 = -[DLWChainBackend initWithPreTLSWrapBackend:](v7, "initWithPreTLSWrapBackend:", v8);
        -[DLWChainTransport setBackend:](self, "setBackend:", v9);
        objc_release(v9);
        objc_release(v8);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport remoteHost](self, "remoteHost"));
        -[DLWBackend backendConnectWithHost:onPort:isConnect:](
          v10,
          "backendConnectWithHost:onPort:isConnect:",
          v11,
          -[DLWChainTransport remotePort](self, "remotePort"),
          1);
        objc_release(v11);
        objc_release(v10);
      }
    }
    v12 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v13 = (unsigned __int8)-[DLWBackend backendHandshake](v12, "backendHandshake");
    objc_release(v12);
  }
  else
  {
    v13 = 1;
  }
  objc_release(v4);
  return v13;
}
