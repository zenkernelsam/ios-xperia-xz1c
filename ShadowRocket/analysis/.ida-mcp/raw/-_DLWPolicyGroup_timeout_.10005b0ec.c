// -[DLWPolicyGroup timeout] @ 0x10005b0ec
int __cdecl -[DLWPolicyGroup timeout](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  int v5; // w22

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("timeout")));
  v5 = (unsigned int)objc_msgSend(v4, "intValue");
  objc_release(v4);
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  if ( v5 )
    return v5;
  else
    return 5;
}
