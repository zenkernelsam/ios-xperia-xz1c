// -[DLWHTTP2RuleMatcher matchPolicyWithResult:block:] @ 0x1000a84bc
void __cdecl -[DLWHTTP2RuleMatcher matchPolicyWithResult:block:](DLWHTTP2RuleMatcher *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  void (__fastcall **v7)(id, id); // x20
  __int64 v8; // x1
  id v9; // x21
  NSString *v10; // x23
  NSString *v11; // x23
  NSString *v12; // x24
  double v13; // d0

  v6 = objc_retain(a3);
  v7 = (void (__fastcall **)(id, id))objc_retain(a4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher finalHost](self, "finalHost"));
  if ( !v6 )
    v6 = (id)objc_opt_new(&OBJC_CLASS___DLWRuleResult, v8);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher url](self, "url"));
  objc_msgSend(v6, "setQuery:", v10);
  objc_release(v10);
  objc_msgSend(v6, "setValue:", 16);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher policy](self, "policy"));
  v12 = objc_retainAutoreleasedReturnValue(-[NSString uppercaseString](v11, "uppercaseString"));
  objc_msgSend(v6, "maybeVpnWithHost:name:", v9, v12);
  objc_release(v12);
  objc_release(v11);
  -[DLWHTTP2RuleMatcher matchTime](self, "matchTime");
  objc_msgSend(v6, "setElapsed:", (unsigned int)v13);
  if ( v7 )
    v7[2](v7, v6);
  objc_release(v9);
  objc_release(v7);
  objc_release(v6);
}
