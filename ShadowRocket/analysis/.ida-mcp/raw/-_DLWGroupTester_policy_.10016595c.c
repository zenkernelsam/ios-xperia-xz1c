// -[DLWGroupTester policy] @ 0x10016595c
id __cdecl -[DLWGroupTester policy](DLWGroupTester *self, SEL a2)
{
  id v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupPolicyWithHost:](self, "_lookupPolicyWithHost:", 0));
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v3);
}
