// -[DLWPolicyGroup regex] @ 0x10005ac3c
NSString *__cdecl -[DLWPolicyGroup regex](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x22
  void *v5; // x19
  __CFString *v6; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("policy-regex-filter")));
  v5 = objc_msgSend(v4, "copy");
  objc_release(v4);
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  if ( v5 )
    v6 = objc_retain(v5);
  else
    v6 = &stru_100735290;
  objc_release(v5);
  return (NSString *)objc_autoreleaseReturnValue(v6);
}
