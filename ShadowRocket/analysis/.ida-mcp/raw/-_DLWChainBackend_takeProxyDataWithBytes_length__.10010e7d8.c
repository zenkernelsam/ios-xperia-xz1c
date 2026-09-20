// -[DLWChainBackend takeProxyDataWithBytes:length:] @ 0x10010e7d8 size=0x10
unsigned __int64 __cdecl -[DLWChainBackend takeProxyDataWithBytes:length:](
        DLWChainBackend *self,
        SEL a2,
        void *a3,
        unsigned __int64 a4)
{
  return (unsigned __int64)-[DLWBackend takeProxyDataWithBytes:length:](
                             self->_backend,
                             "takeProxyDataWithBytes:length:",
                             a3,
                             a4);
}