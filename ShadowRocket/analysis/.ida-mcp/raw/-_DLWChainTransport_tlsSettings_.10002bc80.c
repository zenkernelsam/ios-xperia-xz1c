// -[DLWChainTransport tlsSettings] @ 0x10002bc80
id __cdecl -[DLWChainTransport tlsSettings](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v3; // x0
  DLWBackend *v4; // x20
  DLWBackend *v5; // x21
  char v6; // w22
  DLWBackend *v7; // x20
  void *v8; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  if ( v3
    && (v4 = v3,
        v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend")),
        v6 = objc_opt_respondsToSelector(v5, "backendTlsSettings"),
        objc_release(v5),
        objc_release(v4),
        (v6 & 1) != 0) )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend backendTlsSettings](v7, "backendTlsSettings"));
    objc_release(v7);
  }
  else
  {
    v8 = 0;
  }
  return objc_autoreleaseReturnValue(v8);
}
