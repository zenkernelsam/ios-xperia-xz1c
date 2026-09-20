// -[DLWDispatchUDPSocket setRemoteAddress:] @ 0x1000220e4 size=0xc
void __cdecl -[DLWDispatchUDPSocket setRemoteAddress:](DLWDispatchUDPSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_remoteAddress, a3);
}