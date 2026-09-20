// -[DLWDNSQuery delegate] @ 0x1000a517c
DLWDNSQueryDelegate *__cdecl -[DLWDNSQuery delegate](DLWDNSQuery *self, SEL a2)
{
  return (DLWDNSQueryDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
