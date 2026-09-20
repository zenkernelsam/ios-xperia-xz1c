// -[DLWChainBackend finalHost] @ 0x10010e37c size=0x10
id __cdecl -[DLWChainBackend finalHost](DLWChainBackend *self, SEL a2)
{
  return -[DLWBackend finalHost](self->_forward, "finalHost");
}