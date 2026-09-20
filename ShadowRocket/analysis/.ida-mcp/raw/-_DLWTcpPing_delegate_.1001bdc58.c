// -[DLWTcpPing delegate] @ 0x1001bdc58
DLWTcpPingDelegate *__cdecl -[DLWTcpPing delegate](DLWTcpPing *self, SEL a2)
{
  return (DLWTcpPingDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
