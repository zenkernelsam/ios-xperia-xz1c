// -[DLWDNSBaseSocket delegate] @ 0x1001c0110 size=0x18
DLWDNSSocketDelegate *__cdecl -[DLWDNSBaseSocket delegate](DLWDNSBaseSocket *self, SEL a2)
{
  return (DLWDNSSocketDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}