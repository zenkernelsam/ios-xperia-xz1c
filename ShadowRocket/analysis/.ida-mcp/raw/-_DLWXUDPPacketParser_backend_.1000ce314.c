// -[DLWXUDPPacketParser backend] @ 0x1000ce314
DLWVmessBackend *__cdecl -[DLWXUDPPacketParser backend](DLWXUDPPacketParser *self, SEL a2)
{
  return (DLWVmessBackend *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_backend));
}
