// -[DLWPolicyGroup setObject:forKeyedSubscript:] @ 0x10005ade4
void __cdecl -[DLWPolicyGroup setObject:forKeyedSubscript:](DLWPolicyGroup *self, SEL a2, id a3, id a4)
{
  id v6; // x20
  id v7; // x21
  NSMutableDictionary *v8; // x0
  NSMutableDictionary *v9; // x22

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  os_unfair_lock_lock(&self->_lock);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v9 = v8;
  if ( v6 )
    -[NSMutableDictionary setObject:forKeyedSubscript:](v8, "setObject:forKeyedSubscript:", v6, v7);
  else
    -[NSMutableDictionary removeObjectForKey:](v8, "removeObjectForKey:", v7);
  objc_release(v7);
  objc_release(v9);
  os_unfair_lock_unlock(&self->_lock);
  objc_release(v6);
}
