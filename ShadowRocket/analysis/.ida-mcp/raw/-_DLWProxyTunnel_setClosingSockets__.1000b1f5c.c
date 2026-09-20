// -[DLWProxyTunnel setClosingSockets:] @ 0x1000b1f5c size=0xc
void __cdecl -[DLWProxyTunnel setClosingSockets:](DLWProxyTunnel *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_closingSockets, a3);
}