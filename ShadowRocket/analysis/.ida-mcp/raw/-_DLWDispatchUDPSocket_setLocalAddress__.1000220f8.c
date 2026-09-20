// -[DLWDispatchUDPSocket setLocalAddress:] @ 0x1000220f8 size=0xc
void __cdecl -[DLWDispatchUDPSocket setLocalAddress:](DLWDispatchUDPSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_localAddress, a3);
}