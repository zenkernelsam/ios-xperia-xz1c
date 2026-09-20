// -[DLWUdpTunnel .cxx_destruct] @ 0x1001bab1c size=0x54
void __cdecl -[DLWUdpTunnel .cxx_destruct](DLWUdpTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_rejectCache, 0);
  objc_storeStrong((id *)&self->_idleTimer, 0);
  objc_storeStrong((id *)&self->_queue, 0);
  objc_storeStrong((id *)&self->_allowPorts, 0);
  objc_storeStrong((id *)&self->_sockets, 0);
}