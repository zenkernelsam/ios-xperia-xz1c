// -[DLWTailscaleTCPConnection delegate] @ 0x10013c340
DLWTailscaleTCPConnectionDelegate *__cdecl -[DLWTailscaleTCPConnection delegate](
        DLWTailscaleTCPConnection *self,
        SEL a2)
{
  return (DLWTailscaleTCPConnectionDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_delegate));
}
