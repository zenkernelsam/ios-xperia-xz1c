// -[DLWTcpStream matchRequestWithState:] @ 0x10017f134
void __cdecl -[DLWTcpStream matchRequestWithState:](DLWTcpStream *self, SEL a2, int a3)
{
  id v5; // x19
  DLWLogger *v6; // x22
  NSNumber *v7; // x23
  char *v8; // x26
  __int64 v9; // x24
  __int64 v10; // d0
  int matchType; // w26
  NSString *v12; // x0
  NSString *v13; // x21
  NSString *v14; // x22
  unsigned __int8 v15; // w23
  DLWRuleManager *v16; // x21
  unsigned __int8 v17; // w22
  DLWLogger *v18; // x21
  NSNumber *v19; // x22
  DLWTcpStream *v20; // x20
  DLWRuleManager *v21; // x21
  OS_dispatch_queue *v22; // x22
  DLWTcpStream *v23; // x20
  _QWORD v24[4]; // [xsp+28h] [xbp-68h] BYREF
  id v25; // [xsp+48h] [xbp-48h]

  if ( (-[DLWBaseStream flags](self, "flags") & 0x4000000) == 0 )
  {
    -[DLWTcpStream cancelTimer](self, "cancelTimer");
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x4000000);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v8 = off_10071D158[a3];
      v9 = -[DLWScriptStream port](self, "port");
      -[DLWScriptStream activeTime](self, "activeTime");
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        3,
        CFSTR("tcp stream <%@> match %s request => %@:%hu, cost => %f ms"),
        v7,
        v8,
        v5,
        v9,
        v10);
      objc_release(v7);
      objc_release(v6);
    }
    if ( a3 == 2 )
      -[DLWScriptStream setProtocol:](self, "setProtocol:", CFSTR("HTTPS"));
    matchType = self->matchType;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream matchHost](self, "matchHost"));
    if ( v12
      && (v13 = v12,
          v14 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream matchHost](self, "matchHost")),
          v15 = (unsigned __int8)objc_msgSend(v5, "isEqualToString:", v14),
          objc_release(v14),
          objc_release(v13),
          (v15 & 1) != 0) )
    {
      if ( matchType != 1 )
        goto LABEL_9;
    }
    else
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v17 = -[DLWRuleManager mitmDecryptWithHost:port:](
              v16,
              "mitmDecryptWithHost:port:",
              v5,
              -[DLWScriptStream port](self, "port"));
      objc_release(v16);
      -[DLWTcpStream setMatchHost:](self, "setMatchHost:", 0);
      if ( (v17 & 1) == 0 )
      {
LABEL_9:
        if ( -[DLWScriptStream isIPDestination](self, "isIPDestination") )
          -[DLWTcpStream matchIpDestination](self, "matchIpDestination");
        else
          -[DLWTcpStream matchDomainRequest](self, "matchDomainRequest");
LABEL_16:
        objc_release(v5);
        return;
      }
    }
    if ( byte_100804E10 == 1 )
    {
      v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v18,
        "log:format:",
        3,
        CFSTR("tcp stream <%@> mitm ssl host => %@:%hu"),
        v19,
        v5,
        -[DLWScriptStream port](self, "port"));
      objc_release(v19);
      objc_release(v18);
    }
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800);
    -[DLWScriptStream setProtocol:](self, "setProtocol:", CFSTR("HTTPS"));
    v20 = objc_retain(self);
    v21 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](v20, "queue"));
    v24[0] = _NSConcreteStackBlock;
    v24[1] = 3254779904LL;
    v24[2] = sub_10017F464;
    v24[3] = &unk_10071D170;
    v25 = v20;
    v23 = objc_retain(v20);
    -[DLWRuleManager lookupCertsWithHost:queue:callback:](v21, "lookupCertsWithHost:queue:callback:", v5, v22, v24);
    objc_release(v22);
    objc_release(v21);
    objc_release(v25);
    objc_release(v23);
    goto LABEL_16;
  }
}
