// -[DLWTcpStream matchDomainRequest] @ 0x10017f4f4
void __cdecl -[DLWTcpStream matchDomainRequest](DLWTcpStream *self, SEL a2)
{
  DLWRuleManager *v3; // x21
  NSString *v4; // x22
  id v5; // x19
  NSString *v6; // x21
  id v7; // x20
  _QWORD v8[4]; // [xsp+8h] [xbp-48h] BYREF
  id v9; // [xsp+28h] [xbp-28h]

  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
  v5 = objc_retainAutoreleasedReturnValue(
         -[DLWRuleManager routingRuleOfDomain:port:](
           v3,
           "routingRuleOfDomain:port:",
           v4,
           -[DLWScriptStream port](self, "port")));
  objc_release(v4);
  objc_release(v3);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
  objc_msgSend(v5, "maybeVpnWithHost:", v6);
  objc_release(v6);
  v8[0] = _NSConcreteStackBlock;
  v8[1] = 3254779904LL;
  v8[2] = sub_10017F618;
  v8[3] = &unk_10071D0F8;
  v9 = objc_retain(self);
  v7 = objc_retain(v9);
  objc_msgSend(v7, "asyncMatchRuleWithResult:block:", v5, v8);
  objc_release(v9);
  objc_release(v7);
  objc_release(v5);
}
