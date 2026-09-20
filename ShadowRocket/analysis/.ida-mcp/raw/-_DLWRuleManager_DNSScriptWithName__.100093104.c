// -[DLWRuleManager DNSScriptWithName:] @ 0x100093104
id __cdecl -[DLWRuleManager DNSScriptWithName:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSDictionary *v5; // x21
  id v6; // x20
  void *v7; // x21

  v4 = objc_retain(a3);
  if ( -[DLWRuleManager scriptingEnable](self, "scriptingEnable") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("dns")));
    objc_release(v5);
    if ( v6 )
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v4));
    else
      v7 = 0;
    objc_release(v6);
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  return objc_autoreleaseReturnValue(v7);
}
