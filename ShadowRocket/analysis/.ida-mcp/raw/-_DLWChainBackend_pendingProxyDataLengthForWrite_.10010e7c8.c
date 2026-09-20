// -[DLWChainBackend pendingProxyDataLengthForWrite] @ 0x10010e7c8 size=0x10
unsigned __int64 __cdecl -[DLWChainBackend pendingProxyDataLengthForWrite](DLWChainBackend *self, SEL a2)
{
  return -[DLWBackend pendingProxyDataLengthForWrite](self->_backend, "pendingProxyDataLengthForWrite");
}