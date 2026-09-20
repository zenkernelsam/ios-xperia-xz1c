// -[DLWChainBackend backendHasFailed] @ 0x10010e330 size=0x4c
bool __cdecl -[DLWChainBackend backendHasFailed](DLWChainBackend *self, SEL a2)
{
  if ( -[DLWBackend backendHasFailed](self->_forward, "backendHasFailed") )
    return 1;
  else
    return -[DLWBackend backendHasFailed](self->_backend, "backendHasFailed");
}