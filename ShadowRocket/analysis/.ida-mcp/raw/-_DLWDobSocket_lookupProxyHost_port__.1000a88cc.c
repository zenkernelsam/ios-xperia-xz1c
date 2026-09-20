// -[DLWDobSocket lookupProxyHost:port:] @ 0x1000a88cc size=0x6d4
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDobSocket lookupProxyHost:port:](DLWDobSocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x20
  id v6; // x19
  DLWDNSServer *v7; // x23
  DLWDNSRulePolicy *v8; // x24
  DLWServer *v9; // x22
  DLWDNSServer *v10; // x24
  DLWDNSRulePolicy *v11; // x25
  id v12; // x26
  DLWBackend *v13; // x23
  DLWBackend *v14; // x23
  id v15; // x20
  DLWChainSocket *v16; // x22
  DLWLogger *v17; // x19
  id v18; // x24
  DLWDNSRulePolicy *v19; // x25
  NSString *v20; // x26
  void *v21; // x27
  DLWDNSServer *v22; // x28
  DLWDNSRulePolicy *v23; // x22
  id v24; // x23
  DLWLogger *v25; // x0
  void *v26; // x22
  DLWChainSocket *v27; // x23
  DLWBackend *v28; // x24
  id v29; // x25
  DLWBackend *v30; // x26
  unsigned __int8 v31; // w27
  id v32; // x22
  DLWNetworkUsage *v33; // x23
  void *v34; // x23
  void *v35; // x24
  DLWRuleManager *v36; // x19
  id v37; // x22
  DLWLogger *v38; // x19
  id v39; // x25
  void *v40; // x0
  DLWSocketAddress *v41; // x23
  OS_dispatch_queue *v42; // x21
  void *v43; // x25
  __int64 v44; // x4
  DLWChainSocket *v45; // x25
  id v46; // x24
  DLWNetworkUsage *v47; // x25
  DLWNetworkUsage *v48; // x0
  DLWNetworkUsage *v49; // x21
  DLWDNSServer *v50; // [xsp+28h] [xbp-A8h]
  id v51; // [xsp+30h] [xbp-A0h]
  id v52; // [xsp+38h] [xbp-98h] BYREF
  _QWORD v53[4]; // [xsp+40h] [xbp-90h] BYREF
  id v54; // [xsp+60h] [xbp-70h]
  id v55; // [xsp+68h] [xbp-68h] BYREF
  id location; // [xsp+70h] [xbp-60h] BYREF
  id v57; // [xsp+78h] [xbp-58h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v7, "policy"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy server](v8, "server"));
  objc_release(v8);
  objc_release(v7);
  if ( v9 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v10, "policy"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy group](v11, "group"));
    v13 = objc_retainAutoreleasedReturnValue(
            +[DLWBackend backendWithServer:group:delegate:](
              &OBJC_CLASS___DLWBackend,
              "backendWithServer:group:delegate:",
              v9,
              v12,
              self));
    -[DLWDobSocket setBackend:](self, "setBackend:", v13);
    objc_release(v13);
    objc_release(v12);
    objc_release(v11);
    objc_release(v10);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
    -[DLWBackend backendConnectWithHost:onPort:isConnect:](v14, "backendConnectWithHost:onPort:isConnect:", v6, v4, 0);
    objc_release(v14);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWServer last](v9, "last"));
    objc_release(v9);
    if ( (unsigned int)objc_msgSend(v15, "shouldCloseOnChainMissing") )
    {
      -[DLWDobSocket close](self, "close");
LABEL_34:
      objc_release(v15);
      goto LABEL_35;
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
    -[DLWChainSocket setServer:](v16, "setServer:", v15);
    objc_release(v16);
    if ( byte_100804E10 == 1 )
    {
      v51 = v6;
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
      v50 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v50, "policy"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy name](v19, "name"));
      v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "localizedDescription"));
      v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v22, "policy"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy group](v23, "group"));
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        3,
        CFSTR("dns over proxy <%@> policy => %@ server => %@ group => %@"),
        v18,
        v20,
        v21,
        v24);
      objc_release(v24);
      objc_release(v23);
      objc_release(v22);
      objc_release(v21);
      objc_release(v20);
      objc_release(v19);
      objc_release(v50);
      objc_release(v18);
      v25 = v17;
      v6 = v51;
      objc_release(v25);
    }
    if ( (unsigned int)objc_msgSend(v15, "supportsL3") )
    {
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "lowSocket"));
      objc_msgSend(v26, "setDnsRelay:", 1);
      objc_release(v26);
      v27 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
      v28 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      v29 = objc_retainAutoreleasedReturnValue(-[DLWBackend finalHost](v28, "finalHost"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket backend](self, "backend"));
      v57 = 0;
      v31 = -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
              v27,
              "connectToHost:onPort:withTimeout:error:",
              v29,
              -[DLWBackend finalPort](v30, "finalPort"),
              &v57,
              5.0);
      v32 = objc_retain(v57);
      objc_release(v30);
      objc_release(v29);
      objc_release(v28);
      objc_release(v27);
      if ( (v31 & 1) != 0 )
      {
        v33 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxy](v33, "proxy");
      }
      else
      {
        v33 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "localizedDescription"));
        -[DLWDobSocket closeWithReason:](self, "closeWithReason:", v33);
      }
      objc_release(v33);
      v40 = v32;
      goto LABEL_33;
    }
    v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "finalHost"));
    objc_release(v6);
    v35 = objc_msgSend(v15, "finalPort");
    v36 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v37 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v36, "resolvePtrWithDomain:", v34));
    objc_release(v36);
    if ( v37 )
    {
      if ( byte_100804E10 == 1 )
      {
        v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v39 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
        -[DLWLogger log:format:](
          v38,
          "log:format:",
          3,
          CFSTR("dns over proxy <%@> config resolve host => %@ ptr => %@"),
          v39,
          v34,
          v37);
        objc_release(v39);
        objc_release(v38);
      }
      v6 = objc_retain(v37);
      objc_release(v34);
    }
    else
    {
      v6 = v34;
    }
    v41 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v6, v35));
    if ( v41 )
    {
      if ( !(unsigned int)objc_msgSend(v15, "supportsRemoteECH") )
      {
        v45 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
        v52 = 0;
        -[DLWChainSocket connectToAddress:withTimeout:error:](
          v45,
          "connectToAddress:withTimeout:error:",
          v41,
          &v52,
          5.0);
        v46 = objc_retain(v52);
        objc_release(v45);
        if ( v46 )
        {
          v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "localizedDescription"));
          -[DLWDobSocket closeWithReason:](self, "closeWithReason:", v47);
          v48 = v47;
        }
        else
        {
          v49 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
          -[DLWNetworkUsage proxy](v49, "proxy");
          v48 = v49;
        }
        objc_release(v48);
        goto LABEL_32;
      }
      objc_initWeak(&location, self);
      v42 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v53[0] = _NSConcreteStackBlock;
      v53[1] = 3254779904LL;
      v53[2] = sub_1000A8FC4;
      v53[3] = &unk_100718F80;
      objc_copyWeak(&v55, &location);
      v54 = objc_retain(v41);
      objc_msgSend(v15, "prepareRemoteECHWithQueue:block:", v42, v53);
      objc_release(v42);
      objc_release(v54);
      objc_destroyWeak(&v55);
      objc_destroyWeak(&location);
    }
    else
    {
      if ( ((unsigned int)objc_msgSend(v15, "supportsECH") & 1) != 0 )
      {
        v43 = 0;
        v44 = 90;
      }
      else
      {
        if ( (unsigned int)objc_msgSend(v15, "supportsRemoteECH") )
          v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "serverECH"));
        else
          v43 = 0;
        v44 = 26;
      }
      -[DLWDobSocket lookupHost:port:options:ech:](self, "lookupHost:port:options:ech:", v6, v35, v44, v43);
      objc_release(v43);
    }
    v46 = 0;
LABEL_32:
    objc_release(v41);
    objc_release(v37);
    v40 = v46;
LABEL_33:
    objc_release(v40);
    goto LABEL_34;
  }
  -[DLWDobSocket closeWithReason:](self, "closeWithReason:", CFSTR("proxy unavailable"));
LABEL_35:
  objc_release(v6);
}