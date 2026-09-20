// -[DLWProxyStream socks5LookupHost:port:type:data:] @ 0x100199ea8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWProxyStream socks5LookupHost:port:type:data:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned __int8 a5,
        id a6)
{
  __int64 v7; // x24
  __int64 v8; // x22
  id v10; // x19
  id v11; // x20
  DLWRuleManager *v12; // x0
  DLWRuleManager *v13; // x25
  id v14; // x0
  void *v15; // x21
  DLWLogger *v16; // x24
  NSNumber *v17; // x23
  void *v18; // x25

  v7 = a5;
  v8 = a4;
  v10 = objc_retain(a3);
  v11 = objc_retain(a6);
  v12 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v13 = v12;
  if ( (_DWORD)v7 == 3 )
    v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfDomain:port:](v12, "routingRuleOfDomain:port:", v10, v8));
  else
    v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfHost:port:](v12, "routingRuleOfHost:port:", v10, v8));
  v15 = v14;
  objc_release(v13);
  objc_msgSend(v15, "maybeVpnWithHost:", v10);
  if ( (unsigned int)objc_msgSend(v15, "isReject") )
  {
    -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v15);
    if ( byte_100804E10 == 1 )
      goto LABEL_12;
  }
  else if ( !(unsigned int)objc_msgSend(v15, "isTailscale")
         && (_DWORD)v7 == 3
         && (unsigned int)objc_msgSend(v15, "needsResolve") )
  {
    -[DLWProxyStream socks5LookupHost:port:data:](self, "socks5LookupHost:port:data:", v10, v8, v11);
  }
  else
  {
    -[DLWProxyStream logRecordWithResult:](self, "logRecordWithResult:", v15);
    -[DLWProxyStream socks5SendHost:port:type:data:result:routeHost:](
      self,
      "socks5SendHost:port:type:data:result:routeHost:",
      v10,
      v8,
      v7,
      v11,
      v15,
      v10);
    if ( byte_100804E10 == 1 )
    {
LABEL_12:
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "string"));
      -[DLWLogger log:format:](
        v16,
        "log:format:",
        3,
        CFSTR("proxy stream <%@> socks5 relay => %@:%hu, %@"),
        v17,
        v10,
        v8,
        v18);
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
    }
  }
  objc_release(v15);
  objc_release(v11);
  objc_release(v10);
}
