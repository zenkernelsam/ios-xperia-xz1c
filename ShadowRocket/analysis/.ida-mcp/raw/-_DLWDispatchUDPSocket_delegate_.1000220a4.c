// -[DLWDispatchUDPSocket delegate] @ 0x1000220a4 size=0x18
DLWDispatchUDPSocketDelegate *__cdecl -[DLWDispatchUDPSocket delegate](DLWDispatchUDPSocket *self, SEL a2)
{
  return (DLWDispatchUDPSocketDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}