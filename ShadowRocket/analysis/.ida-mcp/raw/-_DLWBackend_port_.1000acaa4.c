// -[DLWBackend port] @ 0x1000acaa4 size=0x8
unsigned __int16 __cdecl -[DLWBackend port](DLWBackend *self, SEL a2)
{
  return -[DLWBackendAddress port](self->_endpoint, "port");
}