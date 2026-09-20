// -[DLWPolicyGroup setSelectedName:] @ 0x10005aee0
void __cdecl -[DLWPolicyGroup setSelectedName:](DLWPolicyGroup *self, SEL a2, id a3)
{
  id v4; // x20
  __CFString *v5; // x21
  NSMutableDictionary *v6; // x22

  v4 = objc_retain(a3);
  os_unfair_lock_lock(&self->_lock);
  if ( v4 )
    v5 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "uppercaseString"));
  else
    v5 = &stru_100735290;
  v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](
    v6,
    "setObject:forKeyedSubscript:",
    v5,
    CFSTR("policy-select-name"));
  objc_release(v6);
  if ( v4 )
    objc_release(v5);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v4);
}
