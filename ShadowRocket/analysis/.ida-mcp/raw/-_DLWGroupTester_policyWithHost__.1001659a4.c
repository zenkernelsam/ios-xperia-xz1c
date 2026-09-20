// -[DLWGroupTester policyWithHost:] @ 0x1001659a4
id __cdecl -[DLWGroupTester policyWithHost:](DLWGroupTester *self, SEL a2, id a3)
{
  id v4; // x20
  id v5; // x21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupPolicyWithHost:](self, "_lookupPolicyWithHost:", v4));
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v5);
}
