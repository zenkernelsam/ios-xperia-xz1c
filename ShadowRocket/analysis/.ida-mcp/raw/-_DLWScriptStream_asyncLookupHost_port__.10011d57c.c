// -[DLWScriptStream asyncLookupHost:port:] @ 0x10011d57c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream asyncLookupHost:port:](DLWScriptStream *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWLogger *v7; // x22
  const __CFString *v8; // x25
  NSNumber *v9; // x23
  NSString *v10; // x24
  DLWRuleResult *v11; // x23
  id v12; // x22
  NSString *v13; // x23
  void *v14; // x24
  NSString *v15; // x23
  DLWDNSTunnel *v16; // x22
  OS_dispatch_queue *v17; // x21
  _QWORD v18[4]; // [xsp+30h] [xbp-80h] BYREF
  id v19; // [xsp+50h] [xbp-60h]
  id v20; // [xsp+58h] [xbp-58h] BYREF
  __int16 v21; // [xsp+60h] [xbp-50h]
  id location; // [xsp+68h] [xbp-48h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v8 = CFSTR("tcp");
    else
      v8 = CFSTR("proxy");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> async lookup host => %@:%hu => %@"),
        v8,
        v9,
        v6,
        v4,
        v10);
      objc_release(v10);
    }
    else
    {
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> async lookup host => %@:%hu => %@"),
        v8,
        v9,
        v6,
        v4,
        CFSTR("<null>"));
    }
    objc_release(v9);
    objc_release(v7);
  }
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( -[DLWScriptStream isTcpStream](self, "isTcpStream")
    && -[DLWScriptStream isIPDestination](self, "isIPDestination") )
  {
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream lastResult](self, "lastResult"));
    v12 = objc_retainAutoreleasedReturnValue(+[DLWRuleResult ruleManagerForResult:](&OBJC_CLASS___DLWRuleResult, "ruleManagerForResult:", v11));
    objc_release(v11);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "ruleOfIp:resolved:", v13, 0));
    objc_release(v13);
    objc_msgSend(v14, "maybeVpnWithHost:", v6);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    -[DLWScriptStream lookupRuleResult:ip:host:port:](self, "lookupRuleResult:ip:host:port:", v14, v15, v6, v4);
    objc_release(v15);
    objc_release(v14);
    objc_release(v12);
  }
  else
  {
    -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
    objc_initWeak(&location, self);
    v16 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
    v18[0] = _NSConcreteStackBlock;
    v18[1] = 3254779904LL;
    v18[2] = sub_10011D894;
    v18[3] = &unk_100719C48;
    objc_copyWeak(&v20, &location);
    v19 = objc_retain(v6);
    v21 = v4;
    -[DLWDNSTunnel lookup:queue:block:](v16, "lookup:queue:block:", v19, v17, v18);
    objc_release(v17);
    objc_release(v16);
    objc_release(v19);
    objc_destroyWeak(&v20);
    objc_destroyWeak(&location);
  }
  objc_release(v6);
}
