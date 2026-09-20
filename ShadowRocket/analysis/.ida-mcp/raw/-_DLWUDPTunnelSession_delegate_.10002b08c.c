// -[DLWUDPTunnelSession delegate] @ 0x10002b08c size=0x18
DLWUDPTunnelSessionDelegate *__cdecl -[DLWUDPTunnelSession delegate](DLWUDPTunnelSession *self, SEL a2)
{
  return (DLWUDPTunnelSessionDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}