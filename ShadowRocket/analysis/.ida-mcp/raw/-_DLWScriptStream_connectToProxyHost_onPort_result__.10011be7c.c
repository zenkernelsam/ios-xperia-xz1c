// -[DLWScriptStream connectToProxyHost:onPort:result:] @ 0x10011be7c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream connectToProxyHost:onPort:result:](
        DLWScriptStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v6; // x22
  id v8; // x19
  id v9; // x20
  DLWTailscaleTunnel *v10; // x24
  DLWNetworkUsage *v11; // x23
  DLWNetworkUsage *v12; // x24
  DLWBackend *v13; // x23
  DLWTailscaleTunnel *v14; // x25
  DLWNetworkUsage *v15; // x0
  DLWLogger *v16; // x23
  unsigned int v17; // w0
  const __CFString *v18; // x8
  NSNumber *v19; // x24
  void *v20; // x25
  __CFString *v21; // x27
  DLWLogger *v22; // x23
  const __CFString *v23; // x25
  NSNumber *v24; // x24
  void *v25; // x28
  const __CFString *v26; // x0
  __CFString *v27; // x26
  const __CFString *v28; // x8
  void *v29; // x24
  void *v30; // x25
  DLWBackend *v31; // x23
  DLWBackend *v32; // x23
  DLWRuleManager *v33; // x23
  unsigned __int8 v34; // w24
  DLWDNSTunnel *v35; // x23
  OS_dispatch_queue *v36; // x21
  DLWLogger *v37; // x23
  const __CFString *v38; // x25
  NSNumber *v39; // x24
  DLWNetworkUsage *v40; // x21
  DLWNetworkUsage *v41; // x23
  id v42; // [xsp+38h] [xbp-A8h]
  const __CFString *v43; // [xsp+40h] [xbp-A0h]
  _QWORD v44[4]; // [xsp+48h] [xbp-98h] BYREF
  id v45; // [xsp+68h] [xbp-78h]
  id v46; // [xsp+70h] [xbp-70h]
  id v47; // [xsp+78h] [xbp-68h] BYREF
  __int16 v48; // [xsp+80h] [xbp-60h]
  id location; // [xsp+88h] [xbp-58h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  if ( (unsigned int)objc_msgSend(v9, "isTailscale") )
  {
    v10 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    v11 = (DLWNetworkUsage *)objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel routingServerForHost:](v10, "routingServerForHost:", v8));
    objc_release(v10);
    if ( v11 )
    {
      v12 = v11;
LABEL_9:
      -[DLWScriptStream connectToTailscaleHost:port:server:exitNode:](
        self,
        "connectToTailscaleHost:port:server:exitNode:",
        v8,
        v6,
        v12,
        v11 == 0);
      v15 = v12;
LABEL_10:
      objc_release(v15);
      goto LABEL_11;
    }
    v14 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    v12 = (DLWNetworkUsage *)objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel exitNodeRoutingServer](v14, "exitNodeRoutingServer"));
    objc_release(v14);
    if ( v12 )
      goto LABEL_9;
    if ( byte_100804E10 == 1 )
    {
      v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v23 = CFSTR("tcp");
      else
        v23 = CFSTR("proxy");
      v24 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v22,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> tailscale route unavailable => %@:%hu"),
        v23,
        v24,
        v8,
        v6);
      objc_release(v24);
      objc_release(v22);
    }
    -[DLWScriptStream close](self, "close");
  }
  else if ( !-[DLWScriptStream connectToTailscaleHostIfNeeded:port:](
               self,
               "connectToTailscaleHostIfNeeded:port:",
               v8,
               v6) )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    objc_release(v13);
    if ( !v13 )
    {
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v17 = -[DLWScriptStream isTcpStream](self, "isTcpStream");
        v18 = CFSTR("proxy");
        if ( v17 )
          v18 = CFSTR("tcp");
        v43 = v18;
        v19 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
        if ( v20 )
        {
          v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "type"));
        }
        else
        {
          v21 = CFSTR("None");
        }
        v25 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "name"));
        v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "group"));
        v27 = (__CFString *)v26;
        v28 = CFSTR("PROXY");
        if ( v26 )
          v28 = v26;
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          3,
          CFSTR("%@ stream <%@> proxy lookup host => %@:%hu server => %@ policy => %@ group => %@"),
          v43,
          v19,
          v8,
          v6,
          v21,
          v25,
          v28);
        objc_release(v27);
        objc_release(v25);
        if ( v20 )
        {
          objc_release(v21);
          objc_release(v42);
        }
        objc_release(v20);
        objc_release(v19);
        objc_release(v16);
      }
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
      v30 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "group"));
      v31 = objc_retainAutoreleasedReturnValue(
              +[DLWBackend backendWithServer:group:delegate:](
                &OBJC_CLASS___DLWBackend,
                "backendWithServer:group:delegate:",
                v29,
                v30,
                self));
      -[DLWBaseStream setBackend:](self, "setBackend:", v31);
      objc_release(v31);
      objc_release(v30);
      objc_release(v29);
      v32 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      objc_release(v32);
      if ( v32 )
      {
        -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x2000);
        v33 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        if ( -[DLWRuleManager alwaysIPAddress](v33, "alwaysIPAddress") )
        {
          v34 = (unsigned __int8)objc_msgSend(v8, "maybeIpAddress");
          objc_release(v33);
          if ( (v34 & 1) == 0 )
          {
            -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
            objc_initWeak(&location, self);
            v35 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
            v36 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
            v44[0] = _NSConcreteStackBlock;
            v44[1] = 3254779904LL;
            v44[2] = sub_10011C4B8;
            v44[3] = &unk_10071BB80;
            objc_copyWeak(&v47, &location);
            v45 = objc_retain(v8);
            v48 = v6;
            v46 = objc_retain(v9);
            -[DLWDNSTunnel lookup:queue:block:](v35, "lookup:queue:block:", v45, v36, v44);
            objc_release(v36);
            objc_release(v35);
            objc_release(v46);
            objc_release(v45);
            objc_destroyWeak(&v47);
            objc_destroyWeak(&location);
            goto LABEL_11;
          }
        }
        else
        {
          objc_release(v33);
        }
        v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "server"));
        -[DLWScriptStream connectToProxyHost:onPort:server:](self, "connectToProxyHost:onPort:server:", v8, v6, v41);
        v15 = v41;
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v37 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
            v38 = CFSTR("tcp");
          else
            v38 = CFSTR("proxy");
          v39 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v37,
            "log:format:",
            3,
            CFSTR("%@ stream <%@> proxy backend fail to direct %@:%hu"),
            v38,
            v39,
            v8,
            v6);
          objc_release(v39);
          objc_release(v37);
        }
        -[DLWScriptStream lookupHost:port:](self, "lookupHost:port:", v8, v6);
        v40 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage direct](v40, "direct");
        v15 = v40;
      }
      goto LABEL_10;
    }
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
    {
      -[DLWScriptStream socketDidConnect](self, "socketDidConnect");
    }
    else
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x200);
      -[DLWScriptStream sendPendingData](self, "sendPendingData");
    }
  }
LABEL_11:
  objc_release(v9);
  objc_release(v8);
}
