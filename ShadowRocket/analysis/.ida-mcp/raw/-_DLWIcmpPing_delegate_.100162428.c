// -[DLWIcmpPing delegate] @ 0x100162428
DLWIcmpPingDelegate *__cdecl -[DLWIcmpPing delegate](DLWIcmpPing *self, SEL a2)
{
  return (DLWIcmpPingDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
