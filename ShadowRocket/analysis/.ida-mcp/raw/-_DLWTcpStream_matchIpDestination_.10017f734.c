// -[DLWTcpStream matchIpDestination] @ 0x10017f734
void __cdecl -[DLWTcpStream matchIpDestination](DLWTcpStream *self, SEL a2)
{
  NSString *v3; // x20
  DLWRuleManager *v4; // x22
  NSString *v5; // x23
  id v6; // x19
  NSString *v7; // x0
  NSString *v8; // x22
  NSString *v9; // x2
  NSString *v10; // x20
  id v11; // x21
  _QWORD v12[4]; // [xsp+0h] [xbp-60h] BYREF
  id v13; // [xsp+20h] [xbp-40h]
  id v14; // [xsp+28h] [xbp-38h]

  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
  v4 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
  v6 = objc_retainAutoreleasedReturnValue(
         -[DLWRuleManager routingRuleOfDomain:ip:port:](
           v4,
           "routingRuleOfDomain:ip:port:",
           v5,
           v3,
           -[DLWScriptStream port](self, "port")));
  objc_release(v5);
  objc_release(v4);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
  v8 = v7;
  if ( v7 )
    v9 = v7;
  else
    v9 = v3;
  objc_msgSend(v6, "maybeVpnWithHost:", v9);
  objc_release(v8);
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_10017F8A0;
  v12[3] = &unk_10071D1A0;
  v13 = objc_retain(self);
  v14 = v3;
  v10 = objc_retain(v3);
  v11 = objc_retain(v13);
  objc_msgSend(v11, "asyncMatchRuleWithResult:block:", v6, v12);
  objc_release(v14);
  objc_release(v13);
  objc_release(v10);
  objc_release(v11);
  objc_release(v6);
}
