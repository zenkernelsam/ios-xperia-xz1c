// -[DLWScriptStream asyncMatchRuleWithBlock:] @ 0x10011e11c
void __cdecl -[DLWScriptStream asyncMatchRuleWithBlock:](DLWScriptStream *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  DLWLogger *v6; // x22
  const __CFString *v7; // x25
  NSNumber *v8; // x23
  NSString *v9; // x24
  NSString *v10; // x22
  NSUInteger v11; // x23
  DLWRuleManager *v12; // x22
  NSString *v13; // x23
  NSString *v14; // x24
  id v15; // x25

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
  if ( byte_100804E10 == 1 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v7 = CFSTR("tcp");
    else
      v7 = CFSTR("proxy");
    v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    -[DLWLogger log:format:](
      v6,
      "log:format:",
      3,
      CFSTR("%@ stream <%@> async lookup rule url => %@ host => %@ port => %hu"),
      v7,
      v8,
      v9,
      v5,
      -[DLWScriptStream port](self, "port"));
    objc_release(v9);
    objc_release(v8);
    objc_release(v6);
  }
  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
  v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream policy](self, "policy"));
  v11 = -[NSString length](v10, "length");
  objc_release(v10);
  if ( v11 )
  {
    -[DLWScriptStream asyncMatchPolicyWithResult:block:](self, "asyncMatchPolicyWithResult:block:", 0, v4);
  }
  else
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream userAgent](self, "userAgent"));
    v15 = objc_retainAutoreleasedReturnValue(
            -[DLWRuleManager ruleOfUrl:userAgent:host:port:](
              v12,
              "ruleOfUrl:userAgent:host:port:",
              v13,
              v14,
              v5,
              -[DLWScriptStream port](self, "port")));
    objc_release(v14);
    objc_release(v13);
    objc_release(v12);
    objc_msgSend(v15, "maybeVpnWithHost:", v5);
    -[DLWScriptStream asyncMatchRuleWithResult:block:](self, "asyncMatchRuleWithResult:block:", v15, v4);
    objc_release(v15);
  }
  objc_release(v5);
  objc_release(v4);
}
