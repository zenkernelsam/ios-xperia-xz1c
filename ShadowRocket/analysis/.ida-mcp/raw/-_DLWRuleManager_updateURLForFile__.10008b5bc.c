// -[DLWRuleManager updateURLForFile:] @ 0x10008b5bc
id __cdecl -[DLWRuleManager updateURLForFile:](DLWRuleManager *self, SEL a2, id a3)
{
  void *v4; // x20
  id v5; // x19
  void *v6; // x0
  void *v7; // x20
  NSURL *v8; // x21

  v4 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "lastPathComponent"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForName:key:](self, "objectForName:key:", v4, CFSTR("general")));
  objc_release(v4);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "objectForKeyedSubscript:", CFSTR("update-url")));
    v7 = v6;
    if ( v6 && objc_msgSend(v6, "length") )
      v8 = objc_retainAutoreleasedReturnValue(+[NSURL URLWithString:](&OBJC_CLASS___NSURL, "URLWithString:", v7));
    else
      v8 = 0;
    objc_release(v7);
  }
  else
  {
    v8 = 0;
  }
  objc_release(v5);
  return objc_autoreleaseReturnValue(v8);
}
