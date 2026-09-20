// -[DLWRuleManager tunIncludedRoutes] @ 0x10008ed78
id __cdecl -[DLWRuleManager tunIncludedRoutes](DLWRuleManager *self, SEL a2)
{
  NSDictionary *v3; // x20
  NSDictionary *v4; // x20
  id v5; // x19
  __int64 v6; // x0
  void *v7; // x8
  void *v8; // x0
  id v9; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager general](self, "general"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager general](self, "general"));
    v5 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v4, "objectForKeyedSubscript:", CFSTR("tun-included-routes")));
    objc_release(v4);
    if ( !v5
      || (v6 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(v5, v6) & 1) == 0)
      || (v7 = objc_msgSend(v5, "count"), v8 = v5, !v7) )
    {
      v8 = (void *)__NSArray0__;
    }
    v9 = objc_retain(v8);
    objc_release(v5);
  }
  else
  {
    v9 = objc_retain(__NSArray0__);
  }
  return objc_autoreleaseReturnValue(v9);
}
