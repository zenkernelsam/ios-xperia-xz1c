// -[DLWHTTP2RuleMatcher matchBasicRule] @ 0x1000a7e48
id __cdecl -[DLWHTTP2RuleMatcher matchBasicRule](DLWHTTP2RuleMatcher *self, SEL a2)
{
  DLWRuleManager *v3; // x20
  NSString *v4; // x21
  NSString *v5; // x22
  id v6; // x23
  id v7; // x24
  id v8; // x19

  v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher url](self, "url"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher userAgent](self, "userAgent"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher finalHost](self, "finalHost"));
  v7 = objc_retainAutoreleasedReturnValue(
         -[DLWRuleManager ruleOfUrl:userAgent:host:port:](
           v3,
           "ruleOfUrl:userAgent:host:port:",
           v4,
           v5,
           v6,
           -[DLWHTTP2RuleMatcher port](self, "port")));
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher finalHost](self, "finalHost"));
  objc_msgSend(v7, "maybeVpnWithHost:", v8);
  objc_release(v8);
  return objc_autoreleaseReturnValue(v7);
}
