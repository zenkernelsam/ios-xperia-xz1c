// -[DLWGroupTester serverId] @ 0x100165f18
id __cdecl -[DLWGroupTester serverId](DLWGroupTester *self, SEL a2)
{
  id v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWGroupTester _lookupServerId](self, "_lookupServerId"));
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v3);
}
