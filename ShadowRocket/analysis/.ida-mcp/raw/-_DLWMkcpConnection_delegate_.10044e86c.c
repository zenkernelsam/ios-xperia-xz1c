// -[DLWMkcpConnection delegate] @ 0x10044e86c
DLWMkcpConnectionDelegate *__cdecl -[DLWMkcpConnection delegate](DLWMkcpConnection *self, SEL a2)
{
  return (DLWMkcpConnectionDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
