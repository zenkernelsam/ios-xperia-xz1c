// -[DLWRuleManager evaluateCronScriptWithName:] @ 0x100093814
void __cdecl -[DLWRuleManager evaluateCronScriptWithName:](DLWRuleManager *self, SEL a2, id a3)
{
  id v4; // x19
  NSDictionary *v5; // x21
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  id v9; // x0

  v4 = objc_retain(a3);
  if ( -[DLWRuleManager scriptingEnable](self, "scriptingEnable") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager scripts](self, "scripts"));
    v6 = objc_retainAutoreleasedReturnValue(-[NSDictionary objectForKeyedSubscript:](v5, "objectForKeyedSubscript:", CFSTR("cron")));
    objc_release(v5);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v4));
      v8 = v7;
      if ( v7 )
        v9 = objc_unsafeClaimAutoreleasedReturnValue(objc_msgSend(v7, "evaluate"));
      objc_release(v8);
    }
    objc_release(v6);
  }
  objc_release(v4);
}
