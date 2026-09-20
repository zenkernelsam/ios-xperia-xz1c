// -[DLWTunnelControlDispatcher setProvider:] @ 0x1001de6ec size=0xc
void __cdecl -[DLWTunnelControlDispatcher setProvider:](DLWTunnelControlDispatcher *self, SEL a2, id a3)
{
  objc_storeWeak((id *)&self->_provider, a3);
}