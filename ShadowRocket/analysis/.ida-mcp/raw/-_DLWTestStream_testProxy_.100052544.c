// -[DLWTestStream testProxy] @ 0x100052544
void __cdecl -[DLWTestStream testProxy](DLWTestStream *self, SEL a2)
{
  DLWServer *v3; // x21
  DLWServer *v4; // x25
  id v5; // x21
  DLWServer *v6; // x24
  NSNumber *v7; // x28
  NSString *v8; // x22
  id v9; // x23
  NSString *v10; // x26
  DLWServer *v11; // x21
  DLWServer *v12; // x27
  void *v13; // x24
  NSString *v14; // x23
  NSNumber *v15; // x22
  void *v16; // x28
  NSString *v17; // x19
  __int64 v18; // x25
  NSString *v19; // x21
  NSString *v20; // x25
  NSString *v21; // x0
  NSString *p_isa; // x21
  __int64 v23; // x19
  NSURL *v24; // x21
  NSNumber *v25; // x22
  NSURL *v26; // x19
  NSNumber *v27; // x24
  unsigned __int16 v28; // w23
  DLWServer *v29; // x27
  NSURL *v30; // x19
  NSString *v31; // x21
  DLWRuleManager *v32; // x19
  id v33; // x22
  DLWLogger *v34; // x19
  NSString *v35; // x24
  NSString *v36; // x19
  DLWBackend *v37; // x19
  DLWServer *v38; // x24
  DLWLogger *v39; // x19
  NSString *v40; // x23
  DLWChainSocket *v41; // x19
  DLWLogger *v42; // x19
  NSString *v43; // x23
  DLWServer *v44; // x24
  id v45; // x25
  DLWLowSocket *v46; // x19
  DLWChainSocket *v47; // x19
  DLWBackend *v48; // x24
  id v49; // x25
  DLWBackend *v50; // x26
  unsigned __int8 v51; // w27
  NSString *v52; // x23
  DLWNetworkUsage *v53; // x24
  DLWRuleManager *v54; // x19
  DLWLogger *v55; // x19
  NSString *v56; // x25
  DLWNetworkUsage *v57; // x19
  DLWSocketAddress *v58; // x25
  OS_dispatch_queue *v59; // x20
  DLWLogger *v60; // x19
  NSString *v61; // x24
  void *v62; // x25
  DLWServer *v63; // x19
  DLWNetworkUsage *v64; // x0
  const __CFString *v65; // x2
  id v66; // x26
  __int64 v67; // x27
  DLWDNSTunnel *v68; // x28
  OS_dispatch_queue *v69; // x20
  void *v70; // [xsp+20h] [xbp-100h]
  DLWServer *v71; // [xsp+50h] [xbp-D0h]
  DLWServer *v72; // [xsp+58h] [xbp-C8h]
  _QWORD v73[4]; // [xsp+60h] [xbp-C0h] BYREF
  id v74; // [xsp+80h] [xbp-A0h] BYREF
  _QWORD v75[4]; // [xsp+88h] [xbp-98h] BYREF
  id v76; // [xsp+A8h] [xbp-78h]
  id v77; // [xsp+B0h] [xbp-70h] BYREF
  id location; // [xsp+B8h] [xbp-68h] BYREF
  id v79[2]; // [xsp+C0h] [xbp-60h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
  v4 = (DLWServer *)objc_retainAutoreleasedReturnValue(-[DLWServer last](v3, "last"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v4, "finalHost"));
  -[DLWTestStream setHost:](self, "setHost:", v5);
  objc_release(v5);
  -[DLWTestStream setPort:](self, "setPort:", -[DLWServer finalPort](v4, "finalPort"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTestStream uuid](self, "uuid"));
  v8 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v4, "uuid"));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v4, "localizedDescription"));
  v72 = v4;
  if ( v4 == v6 )
  {
    p_isa = objc_retainAutoreleasedReturnValue(-[DLWTestStream host](self, "host"));
    v23 = -[DLWTestStream port](self, "port");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v4, "type"));
    v12 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("test stream <%@> [%@/%@] => %@:%hu type => %@"),
              v7,
              v8,
              v9,
              p_isa,
              v23,
              v10));
    -[DLWTestStream setInfo:](self, "setInfo:", v12);
  }
  else
  {
    v71 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
    v10 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWServer finalHost](v71, "finalHost"));
    v11 = v4;
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
    v13 = v9;
    v14 = v8;
    v15 = v7;
    v16 = (void *)-[DLWServer finalPort](v12, "finalPort");
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTestStream host](self, "host"));
    v18 = -[DLWTestStream port](self, "port");
    v19 = objc_retainAutoreleasedReturnValue(-[DLWServer type](v11, "type"));
    v70 = v16;
    v7 = v15;
    v8 = v14;
    v9 = v13;
    v20 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("test stream <%@> [%@/%@] => %@:%hu => %@:%hu type => %@"),
              v7,
              v8,
              v13,
              v10,
              v70,
              v17,
              v18,
              v19));
    -[DLWTestStream setInfo:](self, "setInfo:", v20);
    objc_release(v20);
    v21 = v19;
    p_isa = (NSString *)&v71->super.isa;
    objc_release(v21);
    objc_release(v17);
  }
  objc_release(v12);
  objc_release(v10);
  objc_release(p_isa);
  objc_release(v9);
  objc_release(v8);
  objc_release(v7);
  v24 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
  v25 = objc_retainAutoreleasedReturnValue(-[NSURL port](v24, "port"));
  if ( v25 )
  {
    v26 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
    v27 = objc_retainAutoreleasedReturnValue(-[NSURL port](v26, "port"));
    v28 = (unsigned __int16)-[NSNumber intValue](v27, "intValue");
    objc_release(v27);
    objc_release(v26);
  }
  else
  {
    v28 = 80;
  }
  v29 = v72;
  objc_release(v25);
  objc_release(v24);
  v30 = objc_retainAutoreleasedReturnValue(-[DLWTestStream URL](self, "URL"));
  v31 = objc_retainAutoreleasedReturnValue(-[NSURL host](v30, "host"));
  objc_release(v30);
  v32 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v33 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v32, "resolvePtrWithDomain:", v31));
  objc_release(v32);
  if ( v33 )
  {
    if ( byte_100804E10 == 1 )
    {
      v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v35 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](v34, "log:format:", 0, CFSTR("%@ config resolve host => %@ ptr => %@"), v35, v31, v33);
      objc_release(v35);
      objc_release(v34);
    }
    v36 = (NSString *)objc_retain(v33);
    objc_release(v31);
    v31 = v36;
  }
  v37 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
  v38 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
  -[DLWBackend backendConnectWithHost:onPort:isConnect:](
    v37,
    "backendConnectWithHost:onPort:isConnect:",
    v31,
    v28,
    v72 != v38);
  objc_release(v38);
  objc_release(v37);
  if ( -[DLWServer shouldCloseOnChainMissing](v72, "shouldCloseOnChainMissing") )
  {
    if ( byte_100804E10 == 1 )
    {
      v39 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v40 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      -[DLWLogger log:format:](v39, "log:format:", 0, CFSTR("%@ close => close-if-proxy-chain-missing=true"), v40);
      objc_release(v40);
      objc_release(v39);
    }
    -[DLWTestStream closeWithReason:](self, "closeWithReason:", CFSTR("proxy chain missing"));
  }
  else
  {
    v41 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    -[DLWChainSocket setServer:](v41, "setServer:", v72);
    objc_release(v41);
    if ( byte_100804E10 == 1 )
    {
      v42 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v43 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
      v44 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
      v45 = objc_retainAutoreleasedReturnValue(-[DLWServer logDescription](v44, "logDescription"));
      -[DLWLogger log:format:](v42, "log:format:", 0, CFSTR("%@ start to test => %@"), v43, v45);
      objc_release(v45);
      objc_release(v44);
      objc_release(v43);
      objc_release(v42);
    }
    if ( -[DLWServer supportsL3](v72, "supportsL3") )
    {
      v46 = objc_retainAutoreleasedReturnValue(-[DLWServer lowSocket](v72, "lowSocket"));
      -[DLWLowSocket start](v46, "start");
      objc_release(v46);
      v47 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
      v48 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v49 = objc_retainAutoreleasedReturnValue(-[DLWBackend finalHost](v48, "finalHost"));
      v50 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
      v79[0] = 0;
      v51 = -[DLWChainSocket connectToHost:onPort:withTimeout:error:](
              v47,
              "connectToHost:onPort:withTimeout:error:",
              v49,
              -[DLWBackend finalPort](v50, "finalPort"),
              v79,
              3.0);
      v52 = (NSString *)objc_retain(v79[0]);
      objc_release(v50);
      objc_release(v49);
      objc_release(v48);
      objc_release(v47);
      if ( (v51 & 1) != 0 )
      {
        v53 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
        -[DLWNetworkUsage proxy](v53, "proxy");
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v60 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v61 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
          v62 = objc_retainAutoreleasedReturnValue(-[NSString localizedDescription](v52, "localizedDescription"));
          -[DLWLogger log:format:](v60, "log:format:", 0, CFSTR("%@ connect error => %@"), v61, v62);
          objc_release(v62);
          objc_release(v61);
          objc_release(v60);
        }
        v63 = objc_retainAutoreleasedReturnValue(-[DLWTestStream server](self, "server"));
        -[DLWServer setFails:](v63, "setFails:", (unsigned int)-[DLWServer fails](v63, "fails") + 1);
        objc_release(v63);
        v64 = objc_retainAutoreleasedReturnValue(-[NSString localizedDescription](v52, "localizedDescription"));
        v53 = v64;
        if ( v64 )
          v65 = (const __CFString *)v64;
        else
          v65 = CFSTR("connect error");
        -[DLWTestStream closeWithReason:](self, "closeWithReason:", v65);
      }
      v29 = v72;
    }
    else
    {
      v52 = objc_retainAutoreleasedReturnValue(-[DLWTestStream host](self, "host"));
      v54 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v53 = (DLWNetworkUsage *)objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v54, "resolvePtrWithDomain:", v52));
      objc_release(v54);
      if ( v53 )
      {
        if ( byte_100804E10 == 1 )
        {
          v55 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v56 = objc_retainAutoreleasedReturnValue(-[DLWTestStream info](self, "info"));
          -[DLWLogger log:format:](
            v55,
            "log:format:",
            0,
            CFSTR("%@ config resolve host => %@ ptr => %@"),
            v56,
            v52,
            v53);
          objc_release(v56);
          objc_release(v55);
        }
        v57 = objc_retain(v53);
        objc_release(v52);
        v52 = (NSString *)&v57->super.isa;
      }
      v58 = objc_retainAutoreleasedReturnValue(
              +[DLWSocketAddress addressWithHost:port:](
                &OBJC_CLASS___DLWSocketAddress,
                "addressWithHost:port:",
                v52,
                -[DLWTestStream port](self, "port")));
      if ( v58 )
      {
        if ( -[DLWServer supportsRemoteECH](v72, "supportsRemoteECH") )
        {
          objc_initWeak(&location, self);
          v59 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
          v75[0] = _NSConcreteStackBlock;
          v75[1] = 3254779904LL;
          v75[2] = sub_100052F9C;
          v75[3] = &unk_100718F80;
          objc_copyWeak(&v77, &location);
          v76 = objc_retain(v58);
          -[DLWServer prepareRemoteECHWithQueue:block:](v72, "prepareRemoteECHWithQueue:block:", v59, v75);
          objc_release(v59);
          objc_release(v76);
          objc_destroyWeak(&v77);
          objc_destroyWeak(&location);
        }
        else
        {
          -[DLWTestStream startWithAddress:](self, "startWithAddress:", v58);
        }
      }
      else
      {
        if ( -[DLWServer supportsECH](v72, "supportsECH") )
        {
          v66 = 0;
          v67 = 74;
        }
        else
        {
          if ( -[DLWServer supportsRemoteECH](v72, "supportsRemoteECH") )
            v66 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](v72, "serverECH"));
          else
            v66 = 0;
          v67 = 10;
        }
        objc_initWeak(&location, self);
        v68 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
        v69 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
        v73[0] = _NSConcreteStackBlock;
        v73[1] = 3254779904LL;
        v73[2] = sub_100052FE4;
        v73[3] = &unk_100719210;
        objc_copyWeak(&v74, &location);
        -[DLWDNSTunnel lookup:options:ech:queue:block:](v68, "lookup:options:ech:queue:block:", v52, v67, v66, v69, v73);
        objc_release(v69);
        objc_release(v68);
        objc_destroyWeak(&v74);
        objc_destroyWeak(&location);
        objc_release(v66);
        v29 = v72;
      }
      objc_release(v58);
    }
    objc_release(v53);
    objc_release(v52);
  }
  objc_release(v33);
  objc_release(v31);
  objc_release(v29);
}
