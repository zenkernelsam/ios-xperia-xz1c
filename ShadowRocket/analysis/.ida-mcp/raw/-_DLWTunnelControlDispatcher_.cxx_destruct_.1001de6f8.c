// -[DLWTunnelControlDispatcher .cxx_destruct] @ 0x1001de6f8 size=0x8
void __cdecl -[DLWTunnelControlDispatcher .cxx_destruct](DLWTunnelControlDispatcher *self, SEL a2)
{
  objc_destroyWeak((id *)&self->_provider);
}