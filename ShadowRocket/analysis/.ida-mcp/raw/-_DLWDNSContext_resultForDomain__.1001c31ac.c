// -[DLWDNSContext resultForDomain:] @ 0x1001c31ac
id __cdecl -[DLWDNSContext resultForDomain:](DLWDNSContext *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x21

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    os_unfair_lock_lock(&self->_lock);
    v5 = objc_retainAutoreleasedReturnValue(-[GCDLinkedMap objectForKey:](self->_cacheMap, "objectForKey:", v4));
    os_unfair_lock_unlock(&self->_lock);
  }
  else
  {
    v5 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}
