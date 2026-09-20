// -[DLWGroupTester group] @ 0x1001685bc
DLWGroup *__cdecl -[DLWGroupTester group](DLWGroupTester *self, SEL a2)
{
  return (DLWGroup *)objc_autoreleaseReturnValue(objc_loadWeakRetained((id *)&self->_group));
}
