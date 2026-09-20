// -[DLWProxyStream delegate] @ 0x10019b388
DLWProxyStreamDelegate *__cdecl -[DLWProxyStream delegate](DLWProxyStream *self, SEL a2)
{
  return (DLWProxyStreamDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
