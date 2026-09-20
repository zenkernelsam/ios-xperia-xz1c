// -[DLWRuleManager setObject:forKeyedSubscript:] @ 0x100089c9c
void __cdecl -[DLWRuleManager setObject:forKeyedSubscript:](DLWRuleManager *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  NSString *v8; // x22

  v6 = objc_retain(a4);
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager fileName](self, "fileName"));
  -[DLWRuleManager replace:key:value:](self, "replace:key:value:", v8, v6, v7);
  objc_release(v6);
  objc_release(v7);
  objc_release(v8);
}
