// -[DLWRuleResult policyName] @ 0x1001be5c4
id __cdecl -[DLWRuleResult policyName](DLWRuleResult *self, SEL a2)
{
  __CFString *v3; // x19
  DLWRegexRule *v4; // x0
  DLWRegexRule *v5; // x21
  DLWRegexRule *v6; // x22
  unsigned int v7; // w23
  DLWRuleResult *v8; // x20
  __CFString *v9; // x0
  signed __int64 v10; // x0
  char v11; // w21
  DLWScriptItem *v12; // x21
  __CFString *v13; // x0

  v3 = CFSTR("REJECT");
  if ( !-[DLWRuleResult isQUICBlocked](self, "isQUICBlocked") )
  {
    if ( -[DLWRuleResult isTailscale](self, "isTailscale") )
    {
      v3 = CFSTR("TAILSCALE");
      return objc_autoreleaseReturnValue(v3);
    }
    if ( !-[DLWRuleResult value](self, "value") )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult script](self, "script"));
      objc_release(v12);
      if ( v12 )
      {
        v3 = CFSTR("DIRECT");
        return objc_autoreleaseReturnValue(v3);
      }
    }
    v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](self, "regex"));
    if ( v4 )
    {
      v5 = v4;
      v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult regex](self, "regex"));
      v7 = -[DLWRegexRule isRewrite](v6, "isRewrite");
      objc_release(v6);
      objc_release(v5);
      if ( v7 )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
        v9 = (__CFString *)objc_retainAutoreleasedReturnValue(-[DLWRuleResult policyName](v8, "policyName"));
LABEL_22:
        v3 = v9;
        objc_release(v8);
        return objc_autoreleaseReturnValue(v3);
      }
    }
    v10 = -[DLWRuleResult value](self, "value");
    if ( !v10 )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult rule](self, "rule"));
      if ( v8 )
        v13 = CFSTR("REJECT");
      else
        v13 = CFSTR("DIRECT");
      v9 = objc_retain(v13);
      goto LABEL_22;
    }
    v11 = v10;
    if ( (-[DLWRuleResult flags](self, "flags") & 0x20) == 0 )
    {
      v3 = CFSTR("DIRECT");
      if ( (-[DLWRuleResult flags](self, "flags") & 0x10) == 0 )
      {
        v3 = CFSTR("PROXY");
        if ( (-[DLWRuleResult flags](self, "flags") & 0x40) == 0 )
        {
          if ( (v11 & 0x20) != 0 )
          {
            v3 = CFSTR("REJECT");
          }
          else if ( (v11 & 0x10) == 0 )
          {
            v3 = CFSTR("DIRECT");
          }
        }
      }
    }
  }
  return objc_autoreleaseReturnValue(v3);
}
