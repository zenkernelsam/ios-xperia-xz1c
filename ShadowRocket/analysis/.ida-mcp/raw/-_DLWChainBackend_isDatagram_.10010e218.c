// -[DLWChainBackend isDatagram] @ 0x10010e218 size=0x10
bool __cdecl -[DLWChainBackend isDatagram](DLWChainBackend *self, SEL a2)
{
  return -[DLWBackend isDatagram](self->_backend, "isDatagram");
}