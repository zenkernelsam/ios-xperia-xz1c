// -[DLWHTTP2RuleMatcher matchLogicalRulesWithResult:block:] @ 0x1000a8188
void __cdecl -[DLWHTTP2RuleMatcher matchLogicalRulesWithResult:block:](DLWHTTP2RuleMatcher *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, id); // x20
  void *v8; // x21
  void *v9; // x0
  void *v10; // x22
  double v11; // d0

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
    -[DLWHTTP2RuleMatcher matchWithRules:result:block:](self, "matchWithRules:result:block:", v10, v6, v7);
  }
  else
  {
    -[DLWHTTP2RuleMatcher matchTime](self, "matchTime");
    objc_msgSend(v6, "setElapsed:", (unsigned int)v11);
    if ( v7 )
      v7[2](v7, v6);
  }
  objc_release(v10);
  objc_release(v8);
  objc_release(v7);
  objc_release(v6);
}
