// -[DLWRuleManager parseProxyNames] @ 0x10008bbd8
void __cdecl -[DLWRuleManager parseProxyNames](DLWRuleManager *self, SEL a2)
{
  id v3; // x19
  __int64 v4; // x0
  NSArray *v5; // x21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager objectForKey:](self, "objectForKey:", CFSTR("proxy-names")));
  if ( v3
    && (v4 = objc_opt_class(&OBJC_CLASS___NSArray), (objc_opt_isKindOfClass(v3, v4) & 1) != 0)
    && objc_msgSend(v3, "count") )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithArray:](&OBJC_CLASS___NSArray, "arrayWithArray:", v3));
    -[DLWRuleManager setProxies:](self, "setProxies:", v5);
    objc_release(v5);
  }
  else
  {
    -[DLWRuleManager setProxies:](self, "setProxies:", __NSArray0__);
  }
  objc_release(v3);
}
