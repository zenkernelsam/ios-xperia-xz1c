// -[DLWChainTransport chainSocket] @ 0x10002d0b0 size=0x18
DLWChainSocket *__cdecl -[DLWChainTransport chainSocket](DLWChainTransport *self, SEL a2)
{
  return (DLWChainSocket *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_chainSocket));
}