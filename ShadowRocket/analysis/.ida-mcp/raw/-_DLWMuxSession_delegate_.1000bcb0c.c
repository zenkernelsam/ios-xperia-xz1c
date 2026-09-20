// -[DLWMuxSession delegate] @ 0x1000bcb0c size=0x18
DLWMuxSessionDelegate *__cdecl -[DLWMuxSession delegate](DLWMuxSession *self, SEL a2)
{
  return (DLWMuxSessionDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}