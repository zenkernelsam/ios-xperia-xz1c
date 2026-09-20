// -[DLWChainBackend backendNextReadLength] @ 0x10010e228 size=0x10
unsigned __int64 __cdecl -[DLWChainBackend backendNextReadLength](DLWChainBackend *self, SEL a2)
{
  return -[DLWBackend backendNextReadLength](self->_forward, "backendNextReadLength");
}