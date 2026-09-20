// -[DLWPolicyGroup selectedItem] @ 0x10005b62c
id __cdecl -[DLWPolicyGroup selectedItem](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x19
  void *v4; // x22
  void *v5; // x21
  NSMutableDictionary *v6; // x22
  void *v7; // x19
  NSArray *v8; // x22
  void *v9; // x20
  void *v10; // x22
  void *v11; // x21
  unsigned __int64 v12; // x21
  void *v13; // x0

  os_unfair_lock_lock(&self->_lock);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("policy-select-name")));
  v5 = objc_msgSend(v4, "copy");
  objc_release(v4);
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup parameters](self, "parameters"));
  v7 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v6, "objectForKeyedSubscript:", CFSTR("select")));
  objc_release(v6);
  os_unfair_lock_unlock(&self->_lock);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWPolicyGroup items](self, "items"));
  v9 = -[NSArray copy](v8, "copy");
  objc_release(v8);
  if ( v5 )
  {
    v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "uppercaseString"));
    objc_release(v5);
    if ( !objc_msgSend(v10, "length") || ((unsigned int)objc_msgSend(v9, "containsObject:", v10) & 1) == 0 )
    {
      v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "firstObject"));
      objc_release(v10);
      v10 = v11;
    }
  }
  else
  {
    if ( v7 )
      v12 = (int)objc_msgSend(v7, "intValue");
    else
      v12 = 0;
    if ( v12 >= (unsigned __int64)objc_msgSend(v9, "count") )
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "firstObject"));
    else
      v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "objectAtIndexedSubscript:", v12));
    v10 = v13;
  }
  objc_release(v9);
  objc_release(v7);
  return objc_autoreleaseReturnValue(v10);
}
