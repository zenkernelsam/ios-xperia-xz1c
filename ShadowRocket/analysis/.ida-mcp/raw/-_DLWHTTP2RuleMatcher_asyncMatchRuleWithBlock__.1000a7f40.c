// -[DLWHTTP2RuleMatcher asyncMatchRuleWithBlock:] @ 0x1000a7f40
void __cdecl -[DLWHTTP2RuleMatcher asyncMatchRuleWithBlock:](DLWHTTP2RuleMatcher *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  NSNumber *v7; // x23
  NSString *v8; // x24
  id v9; // x25
  NSString *v10; // x21
  NSUInteger v11; // x22
  id v12; // x21
  NSString *v13; // x22
  void *v14; // x22
  NSString *v15; // x24
  void *v16; // x23
  id v17; // x24

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher uuid](self, "uuid"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher streamId](self, "streamId"));
    v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher url](self, "url"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher finalHost](self, "finalHost"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      3,
      CFSTR("http2 stream <%@> request <%@> async match rule url => %@ host => %@ port => %hu"),
      v6,
      v7,
      v8,
      v9,
      -[DLWHTTP2RuleMatcher port](self, "port"));
    objc_release(v9);
    objc_release(v8);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher policy](self, "policy"));
  v11 = -[NSString length](v10, "length");
  objc_release(v10);
  if ( !v11 )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher matchBasicRule](self, "matchBasicRule"));
    if ( (unsigned int)objc_msgSend(v12, "needsResolve") )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher destIP](self, "destIP"));
      objc_release(v13);
      if ( !v13 )
      {
        -[DLWHTTP2RuleMatcher resolveHostAndMatchRulesWithResult:block:](
          self,
          "resolveHostAndMatchRulesWithResult:block:",
          v12,
          v4);
        goto LABEL_11;
      }
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "ruleManager"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2RuleMatcher destIP](self, "destIP"));
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v14, "ruleOfIp:resolved:", v15, 1));
      objc_release(v15);
      LODWORD(v15) = (unsigned int)objc_msgSend(v16, "order");
      if ( (unsigned int)v15 < (unsigned int)objc_msgSend(v12, "order") )
      {
        v17 = objc_retain(v16);
        objc_release(v12);
        v12 = v17;
      }
      objc_release(v16);
      objc_release(v14);
    }
    -[DLWHTTP2RuleMatcher matchLogicalRulesWithResult:block:](self, "matchLogicalRulesWithResult:block:", v12, v4);
LABEL_11:
    objc_release(v12);
    goto LABEL_12;
  }
  -[DLWHTTP2RuleMatcher matchPolicyWithResult:block:](self, "matchPolicyWithResult:block:", 0, v4);
LABEL_12:
  objc_release(v4);
}
