// -[DLWTrojanBackend shouldCloseGracefully] @ 0x10013e1f8 size=0x18
bool __cdecl -[DLWTrojanBackend shouldCloseGracefully](DLWTrojanBackend *self, SEL a2)
{
  DLWWSBackend *backend; // x0

  backend = self->_backend;
  if ( backend )
    LOBYTE(backend) = -[DLWWSBackend websocketClose](backend, "websocketClose");
  return (char)backend;
}