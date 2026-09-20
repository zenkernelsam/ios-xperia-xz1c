// -[DLWRuleManager objectForKeyedSubscript:] @ 0x100089c28
id __cdecl -[DLWRuleManager objectForKeyedSubscript:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x20
  NSString *v5; // x21
  id v6; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForName:key:](self, "objectForName:key:", v5, v4));
  objc_release(v4);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v6);
}
