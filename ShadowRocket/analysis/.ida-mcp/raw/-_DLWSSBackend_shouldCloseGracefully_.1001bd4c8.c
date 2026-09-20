// -[DLWSSBackend shouldCloseGracefully] @ 0x1001bd4c8 size=0x18
bool __cdecl -[DLWSSBackend shouldCloseGracefully](DLWSSBackend *self, SEL a2)
{
  DLWWSBackend *backend; // x0

  backend = self->_backend;
  if ( backend )
    LOBYTE(backend) = -[DLWWSBackend websocketClose](backend, "websocketClose");
  return (char)backend;
}