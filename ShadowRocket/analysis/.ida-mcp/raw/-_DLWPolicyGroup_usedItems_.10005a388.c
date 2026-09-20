// -[DLWPolicyGroup usedItems] @ 0x10005a388
id __cdecl -[DLWPolicyGroup usedItems](DLWPolicyGroup *self, SEL a2)
{
  void *v3; // x0
  void *v4; // x20
  id v5; // x21

  os_unfair_lock_lock(&self->_lock);
  v3 = -[NSArray copy](self->items, "copy");
  v4 = v3;
  if ( !v3 )
    v3 = (void *)__NSArray0__;
  v5 = objc_retain(v3);
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v5);
}
