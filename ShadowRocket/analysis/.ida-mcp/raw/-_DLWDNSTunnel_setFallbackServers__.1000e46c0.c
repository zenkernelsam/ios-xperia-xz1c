// -[DLWDNSTunnel setFallbackServers:] @ 0x1000e46c0 size=0xc
void __cdecl -[DLWDNSTunnel setFallbackServers:](DLWDNSTunnel *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_fallbackServers, a3);
}