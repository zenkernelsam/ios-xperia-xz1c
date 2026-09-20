// -[DLWVmessBackend shouldCloseGracefully] @ 0x1000d202c size=0x44
bool __cdecl -[DLWVmessBackend shouldCloseGracefully](DLWVmessBackend *self, SEL a2)
{
  DLWWSBackend *backend; // x0

  if ( (-[DLWBackend flags](self, "flags") & 0x400) != 0 )
    return 0;
  backend = self->_backend;
  if ( !backend )
    return 0;
  else
    return -[DLWWSBackend websocketClose](backend, "websocketClose");
}