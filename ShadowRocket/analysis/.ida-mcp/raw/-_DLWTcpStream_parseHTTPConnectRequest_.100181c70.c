// -[DLWTcpStream parseHTTPConnectRequest] @ 0x100181c70
void __cdecl -[DLWTcpStream parseHTTPConnectRequest](DLWTcpStream *self, SEL a2)
{
  DLWRuleManager *v3; // x21
  NSString *v4; // x22
  NSString *v5; // x23
  id v6; // x19
  NSString *v7; // x21
  id v8; // x20
  _QWORD v9[4]; // [xsp+8h] [xbp-58h] BYREF
  id v10; // [xsp+28h] [xbp-38h]

  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream userAgent](self, "userAgent"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfUserAgent:host:](v3, "routingRuleOfUserAgent:host:", v4, v5));
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  objc_msgSend(v6, "maybeVpnWithHost:", v7);
  objc_release(v7);
  v9[0] = _NSConcreteStackBlock;
  v9[1] = 3254779904LL;
  v9[2] = sub_100181DB0;
  v9[3] = &unk_10071D0F8;
  v10 = objc_retain(self);
  v8 = objc_retain(v10);
  objc_msgSend(v8, "asyncMatchRuleWithResult:block:", v6, v9);
  objc_release(v10);
  objc_release(v8);
  objc_release(v6);
}
