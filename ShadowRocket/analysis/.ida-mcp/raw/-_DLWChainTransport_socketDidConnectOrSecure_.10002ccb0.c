// -[DLWChainTransport socketDidConnectOrSecure] @ 0x10002ccb0 size=0xac
void __cdecl -[DLWChainTransport socketDidConnectOrSecure](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v3; // x0
  DLWBackend *v4; // x20
  DLWBackend *v5; // x21
  unsigned int v6; // w22

  if ( !-[DLWChainTransport switchToHTTP2IfPossible](self, "switchToHTTP2IfPossible") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    if ( v3
      && (v4 = v3,
          v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend")),
          v6 = (unsigned int)-[DLWBackend backendHandshake](v5, "backendHandshake"),
          objc_release(v5),
          objc_release(v4),
          !v6) )
    {
      -[DLWChainTransport readRawDataWithTag:](self, "readRawDataWithTag:", 0);
    }
    else
    {
      -[DLWChainTransport setTransportHandshaked:](self, "setTransportHandshaked:", 1);
      -[DLWChainTransport notifyDidConnectIfReady](self, "notifyDidConnectIfReady");
    }
  }
}