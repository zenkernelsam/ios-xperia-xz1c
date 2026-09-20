// -[DLWTcpStream parseHTTPProxyRequestWithData:] @ 0x10018206c
void __cdecl -[DLWTcpStream parseHTTPProxyRequestWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSNumber *v6; // x22
  NSString *v7; // x23
  __int64 v8; // x24
  __int64 v9; // d0
  DLWHTTPParser *v10; // x22
  unsigned int v11; // w21
  NSString *v12; // x22
  unsigned int v13; // w23
  NSString *v14; // x22
  NSUInteger v15; // x23
  DLWRuleManager *v16; // x21
  NSString *v17; // x22
  unsigned int v18; // w23
  DLWLogger *v19; // x21
  NSNumber *v20; // x22
  NSString *v21; // x23
  DLWHTTPParser *v22; // x21
  NSString *v23; // x21
  DLWTcpStream *v24; // x20
  DLWRuleManager *v25; // x21
  NSString *v26; // x22
  OS_dispatch_queue *v27; // x23
  DLWTcpStream *v28; // x20
  id v29; // x0
  DLWTcpStream *v30; // x20
  _QWORD v31[4]; // [xsp+20h] [xbp-90h] BYREF
  id v32; // [xsp+40h] [xbp-70h]
  _QWORD v33[4]; // [xsp+48h] [xbp-68h] BYREF
  DLWTcpStream *v34; // [xsp+68h] [xbp-48h]

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v8 = -[DLWScriptStream port](self, "port");
    -[DLWScriptStream activeTime](self, "activeTime");
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      3,
      CFSTR("tcp stream <%@> match http request => %@:%hu, cost => %f ms"),
      v6,
      v7,
      v8,
      v9);
    objc_release(v7);
    objc_release(v6);
    objc_release(v5);
  }
  v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v11 = -[DLWHTTPParser method](v10, "method");
  objc_release(v10);
  v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  v13 = -[NSString hasPrefix:](v12, "hasPrefix:", CFSTR("/"));
  objc_release(v12);
  if ( v13 )
  {
    -[DLWTcpStream sendNetworkUsage](self, "sendNetworkUsage");
  }
  else
  {
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v15 = -[NSString length](v14, "length");
    objc_release(v14);
    if ( v15 )
    {
      if ( v11 == 5 )
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x80000);
        v16 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
        v18 = -[DLWRuleManager mitmDecryptWithHost:port:](
                v16,
                "mitmDecryptWithHost:port:",
                v17,
                -[DLWScriptStream port](self, "port"));
        objc_release(v17);
        objc_release(v16);
        if ( !v18 )
        {
          -[DLWTcpStream parseHTTPConnectRequest](self, "parseHTTPConnectRequest");
          goto LABEL_15;
        }
        if ( byte_100804E10 == 1 )
        {
          v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
          -[DLWLogger log:format:](
            v19,
            "log:format:",
            3,
            CFSTR("tcp stream <%@> mitm ssl host => %@:%hu"),
            v20,
            v21,
            -[DLWScriptStream port](self, "port"));
          objc_release(v21);
          objc_release(v20);
          objc_release(v19);
        }
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800);
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xDFFFFFF9);
        v22 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
        -[DLWHTTPParser setType:](v22, "setType:", 1);
        objc_release(v22);
        -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
        v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
        -[DLWScriptStream setDomain:](self, "setDomain:", v23);
        objc_release(v23);
        -[DLWScriptStream setIsAliasName:](self, "setIsAliasName:", 0);
        -[DLWTcpStream sendContinueMessage](self, "sendContinueMessage");
        v24 = objc_retain(self);
        v25 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v26 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](v24, "host"));
        v27 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v24, "queue"));
        v33[0] = _NSConcreteStackBlock;
        v33[1] = 3254779904LL;
        v33[2] = sub_1001824DC;
        v33[3] = &unk_10071D170;
        v34 = v24;
        v28 = objc_retain(v24);
        -[DLWRuleManager lookupCertsWithHost:queue:callback:](v25, "lookupCertsWithHost:queue:callback:", v26, v27, v33);
        objc_release(v27);
        objc_release(v26);
        objc_release(v25);
        v29 = v34;
      }
      else
      {
        v30 = objc_retain(self);
        -[DLWScriptStream setProtocol:](v30, "setProtocol:", CFSTR("HTTP"));
        -[DLWBaseStream setFlags:](v30, "setFlags:", -[DLWBaseStream flags](v30, "flags") | 0x10000000);
        -[DLWScriptStream appendPendingData:](v30, "appendPendingData:", v4);
        v31[0] = _NSConcreteStackBlock;
        v31[1] = 3254779904LL;
        v31[2] = sub_10018256C;
        v31[3] = &unk_10071D0F8;
        v32 = v30;
        v28 = objc_retain(v30);
        -[DLWScriptStream asyncMatchRuleWithBlock:](v28, "asyncMatchRuleWithBlock:", v31);
        v29 = v32;
      }
      objc_release(v29);
      objc_release(v28);
    }
    else
    {
      -[DLWTcpStream sendUnavailableMessage](self, "sendUnavailableMessage");
    }
  }
LABEL_15:
  objc_release(v4);
}
