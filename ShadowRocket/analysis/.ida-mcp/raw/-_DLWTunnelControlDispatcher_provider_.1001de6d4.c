// -[DLWTunnelControlDispatcher provider] @ 0x1001de6d4 size=0x18
DLWPacketTunnelProvider *__cdecl -[DLWTunnelControlDispatcher provider](DLWTunnelControlDispatcher *self, SEL a2)
{
  return (DLWPacketTunnelProvider *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_provider));
}