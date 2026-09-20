// -[DLWScriptStream connectToProxyHost:onPort:server:] @ 0x10011ba2c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream connectToProxyHost:onPort:server:](
        DLWScriptStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  __int64 v6; // x23
  id v8; // x19
  void *v9; // x20
  DLWLogger *v10; // x22
  const __CFString *v11; // x24
  NSNumber *v12; // x23
  unsigned __int16 v13; // w24
  DLWRuleManager *v14; // x25
  id v15; // x22
  DLWLogger *v16; // x25
  const __CFString *v17; // x27
  NSNumber *v18; // x26
  id v19; // x25
  DLWBackend *v20; // x25
  DLWChainSocket *v21; // x23
  DLWChainSocket *v22; // x24
  DLWBackend *v23; // x25
  id v24; // x26
  DLWBackend *v25; // x27
  unsigned __int8 v26; // w28
  DLWNetworkUsage *v27; // x23
  DLWNetworkUsage *v28; // x21
  void *v29; // x23
  DLWNetworkUsage *v30; // x21
  DLWNetworkUsage *v31; // x0
  DLWLogger *v32; // x24
  const __CFString *v33; // x27
  NSNumber *v34; // x25
  void *v35; // x26
  id v36; // [xsp+28h] [xbp-58h] BYREF

  v6 = a4;
  v8 = objc_retain(a3);
  v9 = objc_retainAutoreleasedReturnValue(objc_msgSend(a5, "last"));
  if ( (unsigned int)objc_msgSend(v9, "shouldCloseOnChainMissing") )
  {
    if ( byte_100804E10 == 1 )
    {
      v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v11 = CFSTR("tcp");
      else
        v11 = CFSTR("proxy");
      v12 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v10,
        "log:format:",
        0,
        CFSTR("%@ stream <%@> close error => close-if-proxy-chain-missing=true"),
        v11,
        v12);
      objc_release(v12);
      objc_release(v10);
    }
    -[DLWScriptStream close](self, "close");
  }
  else
  {
    v13 = (unsigned __int16)-[DLWBaseStream flags](self, "flags");
    v14 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v14, "resolvePtrWithDomain:", v8));
    objc_release(v14);
    if ( v15 )
    {
      if ( byte_100804E10 == 1 )
      {
        v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
          v17 = CFSTR("tcp");
        else
          v17 = CFSTR("proxy");
        v18 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v16,
          "log:format:",
          3,
          CFSTR("%@ stream <%@> config resolve host => %@ ptr => %@"),
          v17,
          v18,
          v8,
          v15);
        objc_release(v18);
        objc_release(v16);
      }
      v19 = objc_retain(v15);
      objc_release(v8);
      v8 = v19;
    }
    v20 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
    -[DLWBackend backendConnectWithHost:onPort:isConnect:](
      v20,
      "backendConnectWithHost:onPort:isConnect:",
      v8,
      v6,
      (v13 & 0x1000) == 0);
    objc_release(v20);
    v21 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket setServer:](v21, "setServer:", v9);
    objc_release(v21);
    if ( (unsigned int)objc_msgSend(v9, "supportsL3") )
    {
      -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
      v22 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend finalHost](v23, "finalHost"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v36 = 0;
      v26 = -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
              v22,
              "connectToHost:onPort:withTimeout:error:",
              v24,
              -[DLWBackend finalPort](v25, "finalPort"),
              &v36,
              5.0);
      v27 = (DLWNetworkUsage *)objc_retain(v36);
      objc_release(v25);
      objc_release(v24);
      objc_release(v23);
      objc_release(v22);
      if ( (v26 & 1) != 0 )
      {
        v28 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxy](v28, "proxy");
        objc_release(v28);
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v32 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
            v33 = CFSTR("tcp");
          else
            v33 = CFSTR("proxy");
          v34 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v35 = objc_retainAutoreleasedReturnValue(-[DLWNetworkUsage localizedDescription](v27, "localizedDescription"));
          -[DLWLogger log:format:](
            v32,
            "log:format:",
            0,
            CFSTR("%@ stream <%@> proxy tunnel => connect to host error => %@"),
            v33,
            v34,
            v35);
          objc_release(v35);
          objc_release(v34);
          objc_release(v32);
        }
        -[DLWScriptStream close](self, "close");
      }
      v31 = v27;
    }
    else
    {
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v9, "finalHost"));
      -[DLWScriptStream lookupHost:port:](self, "lookupHost:port:", v29, objc_msgSend(v9, "finalPort"));
      objc_release(v29);
      v30 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxy](v30, "proxy");
      v31 = v30;
    }
    objc_release(v31);
    objc_release(v15);
  }
  objc_release(v9);
  objc_release(v8);
}
