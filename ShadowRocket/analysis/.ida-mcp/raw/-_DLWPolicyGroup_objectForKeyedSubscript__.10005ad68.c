// -[DLWPolicyGroup objectForKeyedSubscript:] @ 0x10005ad68
id __cdecl -[DLWPolicyGroup objectForKeyedSubscript:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x20
  NSMutableDictionary *v5; // x21
  void *v6; // x22

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary valueForKey:](v5, "valueForKey:", v4));
  objc_release(v4);
  objc_release(v5);
  os_unfair_lock_unlock(&self->_lock);
  return objc_autoreleaseReturnValue(v6);
}
