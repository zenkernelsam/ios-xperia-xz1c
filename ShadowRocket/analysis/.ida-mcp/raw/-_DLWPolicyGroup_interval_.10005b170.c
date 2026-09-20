// -[DLWPolicyGroup interval] @ 0x10005b170
int __cdecl -[DLWPolicyGroup interval](DLWPolicyGroup *self, SEL a2)
{
  void *v3; // x19
  NSMutableDictionary *v4; // x22
  void *v5; // x20
  int v6; // w21
  unsigned int v7; // w0

  os_unfair_lock_lock(&self->_lock);
  v3 = -[NSString copy](self->_type, "copy");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v5 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("interval")));
  objc_release(v4);
  os_unfair_lock_unlock(&self->_lock);
  if ( ((unsigned int)objc_msgSend(v3, "isEqualToString:", CFSTR("select")) & 1) != 0 )
  {
    v6 = 86400;
  }
  else
  {
    v6 = 600;
    if ( v5 )
    {
      v7 = (unsigned int)objc_msgSend(v5, "intValue");
      if ( v7 )
        v6 = v7;
      else
        v6 = 600;
    }
  }
  objc_release(v5);
  objc_release(v3);
  return v6;
}
