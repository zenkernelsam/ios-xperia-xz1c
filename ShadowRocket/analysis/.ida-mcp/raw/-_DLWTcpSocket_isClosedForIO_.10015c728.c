// -[DLWTcpSocket isClosedForIO] @ 0x10015c728
bool __cdecl -[DLWTcpSocket isClosedForIO](DLWTcpSocket *self, SEL a2)
{
  return (self->nw_flags & 0x18) != 0;
}
