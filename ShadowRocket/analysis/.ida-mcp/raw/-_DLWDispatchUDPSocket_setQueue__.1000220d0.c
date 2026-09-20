// -[DLWDispatchUDPSocket setQueue:] @ 0x1000220d0 size=0xc
void __cdecl -[DLWDispatchUDPSocket setQueue:](DLWDispatchUDPSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}