// -[DLWDispatchUDPSocket canAcceptBytes] @ 0x100022070 size=0xc
bool __cdecl -[DLWDispatchUDPSocket canAcceptBytes](DLWDispatchUDPSocket *self, SEL a2)
{
  return (LOBYTE(self->flags) >> 2) & 1;
}