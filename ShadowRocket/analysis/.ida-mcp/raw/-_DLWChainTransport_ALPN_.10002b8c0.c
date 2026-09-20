// -[DLWChainTransport ALPN] @ 0x10002b8c0
id __cdecl -[DLWChainTransport ALPN](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWBackend ALPN](v2, "ALPN"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
