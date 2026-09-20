// -[DLWServerManager current] @ 0x10006e478
id __cdecl -[DLWServerManager current](DLWServerManager *self, SEL a2)
{
  id v3; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServerManager _lookupCurrent](self, "_lookupCurrent"));
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v3);
}
