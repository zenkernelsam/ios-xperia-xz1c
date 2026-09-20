// -[DLWTcpTunnel setQueue:] @ 0x1000bb06c size=0xc
void __cdecl -[DLWTcpTunnel setQueue:](DLWTcpTunnel *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_queue, a3);
}