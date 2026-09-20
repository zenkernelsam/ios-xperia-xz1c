// -[DLWChainBackend finalPort] @ 0x10010e38c size=0x10
unsigned __int16 __cdecl -[DLWChainBackend finalPort](DLWChainBackend *self, SEL a2)
{
  return -[DLWBackend finalPort](self->_forward, "finalPort");
}