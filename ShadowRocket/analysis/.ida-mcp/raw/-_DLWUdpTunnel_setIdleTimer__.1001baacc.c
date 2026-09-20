// -[DLWUdpTunnel setIdleTimer:] @ 0x1001baacc size=0xc
void __cdecl -[DLWUdpTunnel setIdleTimer:](DLWUdpTunnel *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_idleTimer, a3);
}