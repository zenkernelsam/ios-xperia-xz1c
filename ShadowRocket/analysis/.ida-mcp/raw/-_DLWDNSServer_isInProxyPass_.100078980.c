// -[DLWDNSServer isInProxyPass] @ 0x100078980
bool __cdecl -[DLWDNSServer isInProxyPass](DLWDNSServer *self, SEL a2)
{
  NSDictionary *v3; // x19
  id v4; // x20
  DLWDNSRulePolicy *v5; // x22
  unsigned __int8 v6; // w21

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer dict](self, "dict"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v3, "objectForKeyedSubscript:", CFSTR("proxy")));
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](self, "policy"));
    v6 = -[DLWDNSRulePolicy isVpn](v5, "isVpn");
    objc_release(v5);
  }
  else
  {
    v6 = 0;
  }
  objc_release(v4);
  objc_release(v3);
  return v6;
}
