// -[DLWPolicyGroup selectedName] @ 0x10005af80
NSString *__cdecl -[DLWPolicyGroup selectedName](DLWPolicyGroup *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x22
  void *v5; // x19
  NSMutableDictionary *v6; // x22
  void *v7; // x20
  NSArray *v8; // x22
  void *v9; // x21
  __CFString *v10; // x0
  unsigned __int64 v11; // x22
  void *v12; // x0
  unsigned __int64 v13; // x2
  __CFString *v14; // x22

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
  if ( !v5 )
  {
    if ( v7 )
      v11 = (int)objc_msgSend(v7, "intValue");
    else
      v11 = 0;
    if ( v11 < (unsigned __int64)objc_msgSend(v9, "count") )
    {
      v12 = v9;
      v13 = v11;
LABEL_11:
      v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "objectAtIndexedSubscript:", v13));
      goto LABEL_12;
    }
LABEL_9:
    if ( !objc_msgSend(v9, "count") )
    {
      v14 = &stru_100735290;
      goto LABEL_13;
    }
    v12 = v9;
    v13 = 0;
    goto LABEL_11;
  }
  if ( !objc_msgSend(v5, "length") )
    goto LABEL_9;
  v10 = objc_retain(v5);
LABEL_12:
  v14 = v10;
LABEL_13:
  objc_release(v9);
  objc_release(v7);
  objc_release(v5);
  return (NSString *)objc_autoreleaseReturnValue(v14);
}
