// -[DLWRuleManager exceptionDomainList] @ 0x10008ee4c
id __cdecl -[DLWRuleManager exceptionDomainList](DLWRuleManager *self, SEL a2)
{
  NSDictionary *v2; // x19
  id v3; // x0
  void *v4; // x20
  void *v5; // x21
  id v6; // x0

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager general](self, "general"));
  v3 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v2, "objectForKeyedSubscript:", CFSTR("skip-proxy")));
  v4 = v3;
  if ( v3 )
    v5 = v3;
  else
    v5 = (void *)__NSArray0__;
  v6 = objc_retainAutoreleaseReturnValue(v5);
  objc_release(v4);
  objc_release(v2);
  return v5;
}
