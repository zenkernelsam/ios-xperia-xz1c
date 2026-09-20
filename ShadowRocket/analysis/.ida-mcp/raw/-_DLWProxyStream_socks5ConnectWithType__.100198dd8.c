// -[DLWProxyStream socks5ConnectWithType:] @ 0x100198dd8
void __cdecl -[DLWProxyStream socks5ConnectWithType:](DLWProxyStream *self, SEL a2, unsigned __int8 a3)
{
  NSString *v3; // x20
  NSString *v5; // x21
  unsigned int v6; // w22
  DLWDNSContext *v7; // x20
  NSString *v8; // x22
  DLWRuleManager *v9; // x21
  DLWRuleManager *v10; // x23
  id v11; // x22
  __int64 v12; // x3
  id v13; // x0
  NSString *v14; // x21
  id v15; // x19
  DLWLogger *v16; // x20
  NSNumber *v17; // x21
  NSString *v18; // x22
  _QWORD v19[4]; // [xsp+20h] [xbp-60h] BYREF
  id v20; // [xsp+40h] [xbp-40h]
  char v21; // [xsp+48h] [xbp-38h]

  LODWORD(v3) = a3;
  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  v6 = -[NSString isFakeIp](v5, "isFakeIp");
  objc_release(v5);
  if ( !v6 )
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v12 = -[DLWScriptStream port](self, "port");
    if ( (_DWORD)v3 == 3 )
      v13 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfDomain:port:](v9, "routingRuleOfDomain:port:", v10, v12));
    else
      v13 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfHost:port:](v9, "routingRuleOfHost:port:", v10, v12));
    v11 = v13;
    goto LABEL_8;
  }
  v7 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  v9 = (DLWRuleManager *)objc_retainAutoreleasedReturnValue(-[DLWDNSContext domainOfAddress:](v7, "domainOfAddress:", v8));
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    -[DLWScriptStream setHost:](self, "setHost:", v9);
    v10 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v11 = objc_retainAutoreleasedReturnValue(
            -[DLWRuleManager routingRuleOfDomain:port:](
              v10,
              "routingRuleOfDomain:port:",
              v3,
              -[DLWScriptStream port](self, "port")));
    objc_release(v3);
    LOBYTE(v3) = 3;
LABEL_8:
    objc_release(v10);
    objc_release(v9);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    objc_msgSend(v11, "maybeVpnWithHost:", v14);
    objc_release(v14);
    v19[0] = _NSConcreteStackBlock;
    v19[1] = 3254779904LL;
    v19[2] = sub_1001990BC;
    v19[3] = &unk_10071D538;
    v20 = objc_retain(self);
    v21 = (char)v3;
    v15 = objc_retain(v20);
    objc_msgSend(v15, "asyncMatchRuleWithResult:block:", v11, v19);
    objc_release(v20);
    objc_release(v15);
    objc_release(v11);
    return;
  }
  if ( byte_100804E10 == 1 )
  {
    v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    -[DLWLogger log:format:](
      v16,
      "log:format:",
      0,
      CFSTR("proxy stream <%@> invalid dummy ip => %@:%hu"),
      v17,
      v18,
      -[DLWScriptStream port](self, "port"));
    objc_release(v18);
    objc_release(v17);
    objc_release(v16);
  }
  -[DLWProxyStream socks5Reject](self, "socks5Reject");
}
