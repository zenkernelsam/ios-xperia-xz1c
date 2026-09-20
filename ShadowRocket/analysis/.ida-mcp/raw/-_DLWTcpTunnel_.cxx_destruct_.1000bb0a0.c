// -[DLWTcpTunnel .cxx_destruct] @ 0x1000bb0a0 size=0x3c
void __cdecl -[DLWTcpTunnel .cxx_destruct](DLWTcpTunnel *self, SEL a2)
{
  objc_storeStrong((id *)&self->_matchScheduler, 0);
  objc_storeStrong((id *)&self->_streams, 0);
  objc_storeStrong((id *)&self->_queue, 0);
}