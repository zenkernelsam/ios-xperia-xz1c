// -[DLWDNSServer policy] @ 0x1000788e8
DLWDNSRulePolicy *__cdecl -[DLWDNSServer policy](DLWDNSServer *self, SEL a2)
{
  DLWDNSRulePolicy *policy; // x0
  DLWDNSRulePolicy *v4; // x20
  NSDictionary *v5; // x21
  id v6; // x22
  DLWDNSRulePolicy *v7; // x0
  DLWDNSRulePolicy *v8; // x8

  policy = self->_policy;
  if ( !policy )
  {
    v4 = objc_alloc(&OBJC_CLASS___DLWDNSRulePolicy);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("proxy")));
    v7 = -[DLWDNSRulePolicy initWithPolicy:](v4, "initWithPolicy:", v6);
    v8 = self->_policy;
    self->_policy = v7;
    objc_release(v8);
    objc_release(v6);
    objc_release(v5);
    policy = self->_policy;
  }
  return objc_retainAutoreleaseReturnValue(policy);
}
