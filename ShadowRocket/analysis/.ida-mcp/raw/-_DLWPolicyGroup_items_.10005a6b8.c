// -[DLWPolicyGroup items] @ 0x10005a6b8
NSArray *__cdecl -[DLWPolicyGroup items](DLWPolicyGroup *self, SEL a2)
{
  NSArray *v3; // x21
  void *v4; // x19
  id v5; // x0
  void *v6; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup lastItems](self, "lastItems"));
  v4 = -[NSArray copy](v3, "copy");
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  if ( v4 )
    v5 = objc_retain(v4);
  else
    v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup freshItems](self, "freshItems"));
  v6 = v5;
  objc_release(v4);
  return (NSArray *)objc_autoreleaseReturnValue(v6);
}
