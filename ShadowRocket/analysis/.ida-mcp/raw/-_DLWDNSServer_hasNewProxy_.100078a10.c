// -[DLWDNSServer hasNewProxy] @ 0x100078a10
bool __cdecl -[DLWDNSServer hasNewProxy](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v3; // x20
  id v4; // x0
  void *v5; // x21
  unsigned __int8 v6; // w22
  DLWDNSRulePolicy *policy; // x0
  DLWDNSRulePolicy *v9; // x20
  NSDictionary *v10; // x21
  id v11; // x22
  DLWDNSRulePolicy *v12; // x0
  DLWDNSRulePolicy *v13; // x8

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("proxy")));
  if ( !v4 )
  {
    objc_release(v3);
    return 0;
  }
  v5 = v4;
  v6 = -[DLWDNSServer isDirect](self, "isDirect");
  objc_release(v5);
  objc_release(v3);
  if ( (v6 & 1) != 0 )
    return 0;
  policy = self->_policy;
  if ( policy )
  {
    -[DLWDNSRulePolicy setNeedsReloadWhenUse:](policy, "setNeedsReloadWhenUse:", 1);
  }
  else
  {
    v9 = objc_alloc(&OBJC_CLASS___DLWDNSRulePolicy);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
    v11 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", CFSTR("proxy")));
    v12 = -[DLWDNSRulePolicy initWithPolicy:](v9, "initWithPolicy:", v11);
    v13 = self->_policy;
    self->_policy = v12;
    objc_release(v13);
    objc_release(v11);
    objc_release(v10);
  }
  return -[DLWDNSRulePolicy isVpn](self->_policy, "isVpn");
}
