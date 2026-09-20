// -[DLWPolicyGroup setRegex:] @ 0x10005acdc
void __cdecl -[DLWPolicyGroup setRegex:](DLWPolicyGroup *self, SEL a2, id a3)
{
  __CFString *v4; // x20
  const __CFString *v5; // x21
  NSMutableDictionary *v6; // x22

  v4 = (__CFString *)objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  if ( v4 )
    v5 = v4;
  else
    v5 = &stru_100735290;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](
    v6,
    "setObject:forKeyedSubscript:",
    v5,
    CFSTR("policy-regex-filter"));
  objc_release(v4);
  objc_release(v6);
  -[DLWPolicyGroup setLastItems:](self, "setLastItems:", 0);
  os_unfair_lock_unlock(&self->_lock);
}
