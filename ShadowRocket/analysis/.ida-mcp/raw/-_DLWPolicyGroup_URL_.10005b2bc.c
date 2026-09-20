// -[DLWPolicyGroup URL] @ 0x10005b2bc
id __cdecl -[DLWPolicyGroup URL](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x22
  __CFString *v5; // x19
  NSURL *v6; // x20

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("url")));
  v5 = (__CFString *)objc_msgSend(v4, "copy");
  objc_release(v4);
  objc_release(v3);
  os_unfair_lock_unlock(&self->_lock);
  if ( ((unsigned int)-[__CFString hasPrefix:](v5, "hasPrefix:", CFSTR("http://")) & 1) == 0
    && ((unsigned int)-[__CFString hasPrefix:](v5, "hasPrefix:", CFSTR("https://")) & 1) == 0 )
  {
    objc_release(v5);
    v5 = CFSTR("http://www.gstatic.com/generate_204");
  }
  v6 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v5));
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
