// -[DLWChainBackend .cxx_destruct] @ 0x10010e8fc size=0x40
void __cdecl -[DLWChainBackend .cxx_destruct](DLWChainBackend *self, SEL a2)
{
  objc_storeStrong((id *)&self->_forward, 0);
  objc_storeStrong((id *)&self->_backend, 0);
}