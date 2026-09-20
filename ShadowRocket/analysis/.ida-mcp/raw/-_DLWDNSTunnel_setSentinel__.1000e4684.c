// -[DLWDNSTunnel setSentinel:] @ 0x1000e4684 size=0xc
void __cdecl -[DLWDNSTunnel setSentinel:](DLWDNSTunnel *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_sentinel, a3);
}