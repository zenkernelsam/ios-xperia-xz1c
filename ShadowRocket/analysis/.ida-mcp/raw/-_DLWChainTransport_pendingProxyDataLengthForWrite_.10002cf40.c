// -[DLWChainTransport pendingProxyDataLengthForWrite] @ 0x10002cf40
unsigned __int64 __cdecl -[DLWChainTransport pendingProxyDataLengthForWrite](DLWChainTransport *self, SEL a2)
{
  DLWBackend *v2; // x19
  unsigned __int64 v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
  v3 = -[DLWBackend pendingProxyDataLengthForWrite](v2, "pendingProxyDataLengthForWrite");
  objc_release(v2);
  return v3;
}
