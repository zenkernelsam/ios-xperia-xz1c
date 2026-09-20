// -[DLWScriptStream asyncMatchRuleWithResult:block:] @ 0x10011e328
void __cdecl -[DLWScriptStream asyncMatchRuleWithResult:block:](DLWScriptStream *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, id); // x20
  void *v8; // x21
  void *v9; // x0
  void *v10; // x22
  double v11; // d0
  NSString *v12; // x24
  NSUInteger v13; // x25
  NSString *v14; // x24
  NSString *v15; // x0
  NSString *v16; // x24
  unsigned int v17; // w25
  NSString *v18; // x24

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(id, id))objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "ruleManager"));
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "logicalRules"));
  v10 = v9;
  if ( v9
    && objc_msgSend(v9, "count")
    && ((unsigned int)objc_msgSend(v6, "isUrlRule") & 1) == 0
    && !(unsigned int)objc_msgSend(v6, "isRoutingRule") )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream policy](self, "policy"));
    v13 = -[NSString length](v12, "length");
    objc_release(v12);
    if ( v13 )
    {
      -[DLWScriptStream asyncMatchPolicyWithResult:block:](self, "asyncMatchPolicyWithResult:block:", v6, v7);
      goto LABEL_6;
    }
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destIP](self, "destIP"));
    objc_release(v14);
    if ( !v14 )
    {
      if ( -[DLWScriptStream isIPDestination](self, "isIPDestination") )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
LABEL_14:
        v18 = v15;
        -[DLWScriptStream setDestIP:](self, "setDestIP:", v15);
        objc_release(v18);
        goto LABEL_15;
      }
      v16 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      v17 = -[NSString maybeIpAddress](v16, "maybeIpAddress");
      objc_release(v16);
      if ( v17 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
        goto LABEL_14;
      }
    }
LABEL_15:
    -[DLWScriptStream matchWithRules:result:block:](self, "matchWithRules:result:block:", v10, v6, v7);
    goto LABEL_6;
  }
  -[DLWScriptStream matchTime](self, "matchTime");
  objc_msgSend(v6, "setElapsed:", (unsigned int)v11);
  v7[2](v7, v6);
LABEL_6:
  objc_release(v10);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}
