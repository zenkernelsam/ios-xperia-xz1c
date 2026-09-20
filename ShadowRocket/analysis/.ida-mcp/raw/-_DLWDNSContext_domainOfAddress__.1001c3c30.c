// -[DLWDNSContext domainOfAddress:] @ 0x1001c3c30
id __cdecl -[DLWDNSContext domainOfAddress:](DLWDNSContext *self, SEL a2, id a3)
{
  id v4; // x20
  void *v5; // x21

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue((id)CFDictionaryGetValue(self->_dummyMap, v4));
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v5);
}
