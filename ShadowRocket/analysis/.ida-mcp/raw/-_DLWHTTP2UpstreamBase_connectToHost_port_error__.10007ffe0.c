// -[DLWHTTP2UpstreamBase connectToHost:port:error:] @ 0x10007ffe0
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTP2UpstreamBase connectToHost:port:error:](
        DLWHTTP2UpstreamBase *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  __int64 v6; // x24
  DLWLogger *v8; // x19
  DLWServer *v9; // x20
  DLWServer *v10; // x21
  id v11; // x20
  void *v12; // x21
  unsigned int v13; // w25
  DLWRuleManager *v14; // x25
  DLWLogger *v15; // x21
  DLWLogger *v16; // x25
  NSNumber *v17; // x26
  DLWLogger *v18; // x25
  DLWChainSocket *v19; // x25
  DLWChainSocket *v20; // x23
  DLWNetworkUsage *v21; // x24
  DLWServer *v22; // x25
  id v23; // x26
  DLWBackend *v24; // x21
  DLWBackend *v25; // x21
  DLWRuleManager *v26; // x25
  DLWLogger *v27; // x25
  NSNumber *v28; // x26
  DLWLogger *v29; // x25
  DLWLogger *v30; // x25
  NSNumber *v31; // x26
  DLWServer *v32; // x27
  NSString *v33; // x28
  DLWBackend *v34; // x25
  DLWChainSocket *v35; // x24
  DLWChainSocket *v36; // x24
  DLWBackend *v37; // x25
  id v38; // x26
  DLWBackend *v39; // x23
  void *v40; // x25
  DLWLogger *v41; // x26
  NSNumber *v42; // x27

  v6 = a4;
  v8 = (DLWLogger *)objc_retain(a3);
  -[DLWHTTP2UpstreamBase setHost:](self, "setHost:", v8);
  -[DLWHTTP2UpstreamBase setPort:](self, "setPort:", v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
  objc_release(v9);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWServer last](v10, "last"));
    objc_release(v10);
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "type"));
    v13 = (unsigned int)objc_msgSend(v12, "isEqualToString:", CFSTR("Tailscale"));
    objc_release(v12);
    if ( v13 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v15 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v14, "resolvePtrWithDomain:", v8));
      objc_release(v14);
      if ( v15 )
      {
        if ( byte_100804E10 == 1 )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v16,
            "log:format:",
            3,
            CFSTR("http2 stream <%@> config resolve host => %@ ptr => %@"),
            v17,
            v8,
            v15);
          objc_release(v17);
          objc_release(v16);
        }
        v18 = objc_retain(v15);
        objc_release(v8);
        v8 = v18;
      }
      v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
      -[DLWChainSocket setServer:](v19, "setServer:", v11);
      objc_release(v19);
      v20 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
      LODWORD(a5) = -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
                      v20,
                      "connectToHost:onPort:withTimeout:error:",
                      v8,
                      v6,
                      a5,
                      5.0);
      objc_release(v20);
      if ( !(_DWORD)a5 )
        goto LABEL_31;
      v21 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
      -[DLWNetworkUsage proxy](v21, "proxy");
      goto LABEL_30;
    }
    v22 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase group](self, "group"));
    v24 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:group:delegate:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:group:delegate:",
              v22,
              v23,
              self));
    -[DLWHTTP2UpstreamBase setBackend:](self, "setBackend:", v24);
    objc_release(v24);
    objc_release(v23);
    objc_release(v22);
    v25 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
    objc_release(v25);
    if ( v25 )
    {
      if ( !(unsigned int)objc_msgSend(v11, "shouldCloseOnChainMissing") )
      {
        v26 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
        v15 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v26, "resolvePtrWithDomain:", v8));
        objc_release(v26);
        if ( v15 )
        {
          if ( byte_100804E10 == 1 )
          {
            v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v28 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v27,
              "log:format:",
              3,
              CFSTR("http2 stream <%@> config resolve host => %@ ptr => %@"),
              v28,
              v8,
              v15);
            objc_release(v28);
            objc_release(v27);
          }
          v29 = objc_retain(v15);
          objc_release(v8);
          v8 = v29;
        }
        if ( byte_100804E10 == 1 )
        {
          v30 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v31 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
          v32 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase server](self, "server"));
          v33 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v32, "type"));
          -[DLWLogger log:format:](
            v30,
            "log:format:",
            3,
            CFSTR("http2 stream <%@> backend initialized for server %@"),
            v31,
            v33);
          objc_release(v33);
          objc_release(v32);
          objc_release(v31);
          objc_release(v30);
        }
        v34 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
        -[DLWBackend backendConnectWithHost:onPort:isConnect:](
          v34,
          "backendConnectWithHost:onPort:isConnect:",
          v8,
          v6,
          1);
        objc_release(v34);
        v35 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
        -[DLWChainSocket setServer:](v35, "setServer:", v11);
        objc_release(v35);
        if ( (unsigned int)objc_msgSend(v11, "supportsL3") )
        {
          v36 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase socket](self, "socket"));
          v37 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
          v38 = objc_retainAutoreleasedReturnValue(-[DLWBackend finalHost](v37, "finalHost"));
          v39 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase backend](self, "backend"));
          LODWORD(a5) = -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
                          v36,
                          "connectToHost:onPort:withTimeout:error:",
                          v38,
                          -[DLWBackend finalPort](v39, "finalPort"),
                          a5,
                          5.0);
          objc_release(v39);
          objc_release(v38);
          objc_release(v37);
          objc_release(v36);
          if ( !(_DWORD)a5 )
          {
LABEL_31:
            objc_release(v15);
            goto LABEL_32;
          }
          v21 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxy](v21, "proxy");
          LOBYTE(a5) = 1;
        }
        else
        {
          v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v11, "finalHost"));
          v40 = objc_msgSend(v11, "finalPort");
          if ( byte_100804E10 == 1 )
          {
            v41 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v42 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
            -[DLWLogger log:format:](
              v41,
              "log:format:",
              3,
              CFSTR("http2 stream <%@> connecting via proxy to %@:%hu"),
              v42,
              v21,
              v40);
            objc_release(v42);
            objc_release(v41);
          }
          LOBYTE(a5) = -[DLWHTTP2UpstreamBase lookupHost:port:error:](self, "lookupHost:port:error:", v21, v40, a5);
        }
LABEL_30:
        objc_release(v21);
        goto LABEL_31;
      }
      if ( byte_100804E10 == 1 )
      {
        v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v15,
          "log:format:",
          3,
          CFSTR("http2 stream <%@> close error => close-if-proxy-chain-missing=true"),
          v21);
LABEL_16:
        LOBYTE(a5) = 0;
        goto LABEL_30;
      }
    }
    else if ( byte_100804E10 == 1 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v21 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2UpstreamBase uuid](self, "uuid"));
      -[DLWLogger log:format:](
        v15,
        "log:format:",
        3,
        CFSTR("http2 stream <%@> backend creation failed, falling back to direct connection"),
        v21);
      goto LABEL_16;
    }
    LOBYTE(a5) = 0;
LABEL_32:
    objc_release(v11);
    goto LABEL_33;
  }
  LOBYTE(a5) = -[DLWHTTP2UpstreamBase lookupHost:port:error:](self, "lookupHost:port:error:", v8, v6, a5);
LABEL_33:
  objc_release(v8);
  return (char)a5;
}
