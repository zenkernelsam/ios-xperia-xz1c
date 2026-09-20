// -[DLWLwipContext outputDelegate] @ 0x1001ab274
DLWLwipContextDelegate *__cdecl -[DLWLwipContext outputDelegate](DLWLwipContext *self, SEL a2)
{
  return (DLWLwipContextDelegate *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_outputDelegate));
}
