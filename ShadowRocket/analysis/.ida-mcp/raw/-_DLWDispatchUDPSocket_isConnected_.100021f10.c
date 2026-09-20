// -[DLWDispatchUDPSocket isConnected] @ 0x100021f10 size=0x10
bool __cdecl -[DLWDispatchUDPSocket isConnected](DLWDispatchUDPSocket *self, SEL a2)
{
  return self->socketFD != -1;
}