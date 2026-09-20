// -[DLWScriptStream connectToTailscaleHost:port:server:exitNode:] @ 0x10011b7b0
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream connectToTailscaleHost:port:server:exitNode:](
        DLWScriptStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5,
        bool a6)
{
  _BOOL4 v6; // w22
  __int64 v8; // x23
  id v10; // x19
  id v11; // x20
  DLWLogger *v12; // x24
  const __CFString *v13; // x27
  NSNumber *v14; // x0
  NSNumber *v15; // x25
  const __CFString *v16; // x8
  DLWChainSocket *v17; // x24
  DLWChainSocket *v18; // x24
  unsigned __int8 v19; // w25
  id v20; // x23
  DLWNetworkUsage *v21; // x0
  DLWNetworkUsage *v22; // x21
  DLWLogger *v23; // x22
  const __CFString *v24; // x26
  NSNumber *v25; // x24
  void *v26; // x25
  id v27; // [xsp+28h] [xbp-58h] BYREF

  v6 = a6;
  v8 = a4;
  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  if ( byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v13 = CFSTR("tcp");
    else
      v13 = CFSTR("proxy");
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v15 = v14;
    v16 = CFSTR("route");
    if ( v6 )
      v16 = CFSTR("exit-node");
    -[DLWLogger log:format:](
      v12,
      "log:format:",
      3,
      CFSTR("%@ stream <%@> tailscale %@ host => %@:%hu"),
      v13,
      v14,
      v16,
      v10,
      v8);
    objc_release(v15);
    objc_release(v12);
  }
  -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
  v17 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  -[DLWChainSocket setServer:](v17, "setServer:", v11);
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
  v27 = 0;
  v19 = -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
          v18,
          "connectToHost:onPort:withTimeout:error:",
          v10,
          v8,
          &v27,
          5.0);
  v20 = objc_retain(v27);
  objc_release(v18);
  if ( (v19 & 1) != 0 )
  {
    v21 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    v22 = v21;
    if ( v6 )
      -[DLWNetworkUsage proxy](v21, "proxy");
    else
      -[DLWNetworkUsage direct](v21, "direct");
    objc_release(v22);
  }
  else
  {
    if ( byte_100804E10 == 1 )
    {
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
        v24 = CFSTR("tcp");
      else
        v24 = CFSTR("proxy");
      v25 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "localizedDescription"));
      -[DLWLogger log:format:](
        v23,
        "log:format:",
        0,
        CFSTR("%@ stream <%@> tailscale connect to host error => %@"),
        v24,
        v25,
        v26);
      objc_release(v26);
      objc_release(v25);
      objc_release(v23);
    }
    -[DLWScriptStream close](self, "close");
  }
  objc_release(v20);
  objc_release(v11);
  objc_release(v10);
}
