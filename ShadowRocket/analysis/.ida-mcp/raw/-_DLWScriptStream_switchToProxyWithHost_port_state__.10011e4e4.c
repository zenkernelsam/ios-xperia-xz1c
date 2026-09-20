// -[DLWScriptStream switchToProxyWithHost:port:state:] @ 0x10011e4e4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream switchToProxyWithHost:port:state:](
        DLWScriptStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned __int8 a5)
{
  int v5; // w21
  __int64 v6; // x22
  id v8; // x19
  DLWLogger *v9; // x21
  const __CFString *v10; // x23
  NSNumber *v11; // x22
  NSNumber *v12; // x0
  const __CFString *v13; // x24
  NSNumber *v14; // x23
  DLWRuleResult *v15; // x23
  id v16; // x21
  DLWRuleResult *v17; // x0
  DLWRuleResult *v18; // x23
  DLWRuleResult *v19; // x24
  NSString *v20; // x24
  DLWLogger *v21; // x24
  const __CFString *v22; // x26
  NSNumber *v23; // x25
  DLWLogger *v24; // x23
  const __CFString *v25; // x25
  NSNumber *v26; // x24
  DLWLogger *v27; // x22
  const __CFString *v28; // x25
  NSNumber *v29; // x24

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x2000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v13 = CFSTR("tcp");
      else
        v13 = CFSTR("proxy");
      v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v9,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> backend server resolve fail => %@:%hu"),
        v13,
        v14,
        v8,
        v6);
      v12 = v14;
      goto LABEL_13;
    }
LABEL_14:
    -[DLWScriptStream close](self, "close");
    goto LABEL_40;
  }
  if ( (unsigned int)(v5 - 1) <= 2 )
  {
    if ( byte_100804E10 == 1 )
    {
      v9 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v10 = CFSTR("tcp");
      else
        v10 = CFSTR("proxy");
      v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v9, "log:format:", 3, CFSTR("%@ stream <%@> switch proxy failed => %@"), v10, v11, v8);
      v12 = v11;
LABEL_13:
      objc_release(v12);
      objc_release(v9);
      goto LABEL_14;
    }
    goto LABEL_14;
  }
  v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
  v16 = objc_retainAutoreleasedReturnValue(+[DLWRuleResult ruleManagerForResult:](&OBJC_CLASS___DLWRuleResult, "ruleManagerForResult:", v15));
  objc_release(v15);
  if ( ((unsigned int)objc_msgSend(v16, "dnsDirectFallbackProxy") & 1) != 0 )
  {
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
    v18 = v17;
    if ( !v17 || !-[DLWRuleResult isFinalRule](v17, "isFinalRule") )
    {
      v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "ruleOfFinal"));
      objc_release(v18);
      -[DLWScriptStream setLastResult:](self, "setLastResult:", v19);
      v18 = v19;
    }
    v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[DLWRuleResult maybeVpnWithHost:](v18, "maybeVpnWithHost:", v20);
    objc_release(v20);
    if ( -[DLWRuleResult isVpn](v18, "isVpn") )
    {
      if ( byte_100804E10 )
      {
        v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
          v22 = CFSTR("tcp");
        else
          v22 = CFSTR("proxy");
        v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v21,
          "log:format:",
          3,
          CFSTR("%@ stream <%@> resolve %@ failed and use proxy"),
          v22,
          v23,
          v8);
        objc_release(v23);
        objc_release(v21);
      }
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x20000);
      -[DLWScriptStream logRecordWithResult:](self, "logRecordWithResult:", v18);
      -[DLWScriptStream connectToProxyHost:onPort:result:](self, "connectToProxyHost:onPort:result:", v8, v6, v18);
    }
    else
    {
      if ( byte_100804E10 )
      {
        v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
          v28 = CFSTR("tcp");
        else
          v28 = CFSTR("proxy");
        v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](v27, "log:format:", 3, CFSTR("%@ stream <%@> switch proxy failed => %@"), v28, v29, v8);
        objc_release(v29);
        objc_release(v27);
      }
      -[DLWScriptStream close](self, "close");
    }
    objc_release(v18);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v24 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v25 = CFSTR("tcp");
      else
        v25 = CFSTR("proxy");
      v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v24,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> dns-direct-fallback-proxy=true => %@:%hu"),
        v25,
        v26,
        v8,
        v6);
      objc_release(v26);
      objc_release(v24);
    }
    -[DLWScriptStream close](self, "close");
  }
  objc_release(v16);
LABEL_40:
  objc_release(v8);
}
