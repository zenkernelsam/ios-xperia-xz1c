// -[DLWPolicyGroup tolerance] @ 0x10005b230
int __cdecl -[DLWPolicyGroup tolerance](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x19
  int v5; // w20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("tolerance")));
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  if ( v4 )
    v5 = (unsigned int)objc_msgSend(v4, "intValue");
  else
    v5 = 100;
  objc_release(v4);
  return v5;
}
