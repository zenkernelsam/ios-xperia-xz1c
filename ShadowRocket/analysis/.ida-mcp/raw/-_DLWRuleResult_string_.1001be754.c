// -[DLWRuleResult string] @ 0x1001be754
id __cdecl -[DLWRuleResult string](DLWRuleResult *self, SEL a2)
{
  NSString *v3; // x20
  DLWRuleResult *v4; // x21
  DLWRuleResult *v5; // x22
  id v6; // x23
  NSString *v7; // x21
  DLWScriptItem *v8; // x20
  DLWScriptItem *v9; // x21
  id v10; // x22
  NSString *v11; // x0
  DLWHTTPRewriteRule *v12; // x20
  NSString *v13; // x19

  if ( !-[DLWRuleResult value](self, "value") )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult script](self, "script"));
    objc_release(v8);
    if ( v8 )
    {
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult script](self, "script"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](v9, "pattern"));
      v11 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("HTTP-REQUEST,%@,DIRECT"),
              v10);
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult rule](self, "rule"));
      objc_release(v12);
      if ( !v12 )
        goto LABEL_2;
      v9 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult rule](self, "rule"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem pattern](v9, "pattern"));
      v11 = +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("MAP-LOCAL,%@,REJECT"),
              v10);
    }
    v3 = objc_retainAutoreleasedReturnValue(v11);
    objc_release(v10);
    objc_release(v9);
    if ( v3 )
      goto LABEL_9;
  }
LABEL_2:
  v3 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWRuleResult ruleString](self, "ruleString"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
  objc_release(v4);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult result](self, "result"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleResult string](v5, "string"));
    v7 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@|%@"), v3, v6));
    objc_release(v3);
    objc_release(v6);
    objc_release(v5);
    v3 = v7;
  }
LABEL_9:
  if ( (-[DLWRuleResult flags](self, "flags") & 0x400) != 0 )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@|BLOCK-QUIC"), v3));
    objc_release(v3);
    v3 = v13;
  }
  return objc_autoreleaseReturnValue(v3);
}
