// -[DLWChainTransport takeProxyDataWithBytes:length:] @ 0x10002cf7c
unsigned __int64 __cdecl -[DLWChainTransport takeProxyDataWithBytes:length:](
        DLWChainTransport *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  DLWBackend *v6; // x21
  void *v7; // x19

  v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  v7 = -[DLWBackend takeProxyDataWithBytes:length:](v6, "takeProxyDataWithBytes:length:", a3, a4);
  objc_release(v6);
  return (unsigned __int64)v7;
}
