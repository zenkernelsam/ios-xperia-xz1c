// -[DLWTestStream delegate] @ 0x100054cf8
DLWTestStreamDelegate *__cdecl -[DLWTestStream delegate](DLWTestStream *self, SEL a2)
{
  return (DLWTestStreamDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
