// -[DLWDNSTunnel resolve:options:callbackQueue:block:] @ 0x1000e0fbc size=0xc9c
void __cdecl -[DLWDNSTunnel resolve:options:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        id a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  id v12; // x21
  DLWRuleManager *v13; // x22
  DLWTailscaleTunnel *v14; // x25
  id v15; // x23
  void *v16; // x25
  DLWLogger *v17; // x22
  DLWLogger *v18; // x26
  void *v19; // x27
  id v20; // x25
  __int64 v21; // x1
  DLWDNSMessage *v22; // x26
  DLWDNSQuery *v23; // x0
  unsigned int v24; // w27
  DLWDNSContext *v25; // x0
  DLWDNSContext *v26; // x28
  __int16 *v27; // x4
  DLWLogger *v28; // x28
  void *v29; // x27
  void *v30; // x0
  _BOOL8 v31; // x5
  double v32; // d0
  _BOOL4 v33; // w8
  DLWLogger *v34; // x27
  id v35; // x0
  void *v36; // x25
  unsigned int v37; // w27
  DLWDNSContext *v38; // x0
  DLWDNSContext *v39; // x28
  __int16 *v40; // x4
  id v41; // x27
  void *v42; // x25
  DLWLogger *v43; // x27
  void *v44; // x28
  DLWLogger *v45; // x0
  DLWDNSQuery *v46; // x28
  DLWLogger *v47; // x27
  void *v48; // x28
  void *v49; // x28
  id v50; // x27
  DLWLogger *v51; // x28
  OS_dispatch_queue *v52; // x28
  DLWLogger *v53; // x24
  id v54; // x0
  void *v55; // x0
  DLWDNSQuery *v56; // x27
  NSMutableSet *v57; // x28
  id v58; // x28
  __CFString *v59; // x28
  unsigned __int8 v60; // w27
  __int64 v61; // x1
  char v62; // w28
  void *v63; // x27
  void *v64; // x27
  DLWDNSQuery *v65; // x0
  void *v66; // x3
  DLWDNSTunnel *v67; // x0
  void *v68; // x24
  void *v69; // x27
  NSArray *v70; // x0
  NSArray *v71; // x28
  __int64 v72; // [xsp+28h] [xbp-E8h]
  __int64 v73; // [xsp+30h] [xbp-E0h]
  __int64 v74; // [xsp+38h] [xbp-D8h]
  void *v75; // [xsp+38h] [xbp-D8h]
  __int64 v76; // [xsp+40h] [xbp-D0h]
  DLWDNSQuery *v77; // [xsp+40h] [xbp-D0h]
  unsigned int v78; // [xsp+48h] [xbp-C8h]
  id v79; // [xsp+48h] [xbp-C8h]
  id v80; // [xsp+48h] [xbp-C8h]
  DLWDNSMessage *v81; // [xsp+48h] [xbp-C8h]
  id v82; // [xsp+48h] [xbp-C8h]
  unsigned __int8 v83; // [xsp+48h] [xbp-C8h]
  id v84; // [xsp+48h] [xbp-C8h]
  _QWORD v85[4]; // [xsp+50h] [xbp-C0h] BYREF
  id v86; // [xsp+70h] [xbp-A0h]
  DLWDNSTunnel *v87; // [xsp+78h] [xbp-98h]
  id v88; // [xsp+80h] [xbp-90h]
  id v89; // [xsp+88h] [xbp-88h]
  id v90; // [xsp+90h] [xbp-80h]
  unsigned __int64 v91; // [xsp+98h] [xbp-78h]
  __int16 v92; // [xsp+A6h] [xbp-6Ah] BYREF
  __CFString *v93; // [xsp+A8h] [xbp-68h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  if ( objc_msgSend(v10, "length") )
  {
    v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v14 = objc_retainAutoreleasedReturnValue(+[DLWTailscaleTunnel sharedInstance](&OBJC_CLASS___DLWTailscaleTunnel, "sharedInstance"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTunnel magicDNSResultForHost:](v14, "magicDNSResultForHost:", v10));
    objc_release(v14);
    if ( (unsigned int)objc_msgSend(v15, "hasAny") )
    {
      if ( -[DLWDNSTunnel supportsIPv6](self, "supportsIPv6") && -[DLWDNSTunnel preferIPv6](self, "preferIPv6") )
        v16 = objc_msgSend(v15, "hasIPv6");
      else
        v16 = 0;
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "preferredIpWithIPv6:", v16));
        -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns response magicdns %@ => %@"), v10, v19);
        objc_release(v19);
        objc_release(v18);
      }
      -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
        self,
        "invokeLookupBlock:onQueue:result:preferIPv6:state:",
        v12,
        v11,
        v15,
        v16,
        6);
      goto LABEL_20;
    }
    if ( (unsigned int)objc_msgSend(v10, "isLocalFQDN") )
    {
      -[DLWDNSTunnel resolveLocal:type:callbackQueue:block:](
        self,
        "resolveLocal:type:callbackQueue:block:",
        v10,
        1,
        v11,
        v12);
LABEL_20:
      objc_release(v15);
      objc_release(v13);
      goto LABEL_21;
    }
    if ( (unsigned int)objc_msgSend(v10, "hasSuffix:", CFSTR(".in-addr.arpa")) )
    {
      v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "decodeInAddrArpa"));
      v22 = (DLWDNSMessage *)objc_opt_new(&OBJC_CLASS___DLWDNSResult, v21);
      -[DLWDNSMessage setIp4:](v22, "setIp4:", v20);
      -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
        self,
        "invokeLookupBlock:onQueue:result:preferIPv6:state:",
        v12,
        v11,
        v22,
        -[DLWDNSTunnel preferIPv6](self, "preferIPv6"),
        0);
LABEL_17:
      v23 = (DLWDNSQuery *)v22;
LABEL_18:
      objc_release(v23);
LABEL_19:
      objc_release(v20);
      goto LABEL_20;
    }
    if ( (a4 & 1) == 0 )
    {
      v92 = 0;
      v24 = -[DLWRuleManager isLowPowerWakeActive](v13, "isLowPowerWakeActive");
      v25 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      v26 = v25;
      if ( v24 )
        v27 = &v92;
      else
        v27 = 0;
      v20 = objc_retainAutoreleasedReturnValue(
              -[DLWDNSContext resultForDomain:expired:stale:](
                v25,
                "resultForDomain:expired:stale:",
                v10,
                (char *)&v92 + 1,
                v27));
      objc_release(v26);
      if ( v20 )
      {
        if ( byte_100804E10 == 1 )
        {
          v28 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v76 = HIBYTE(v92);
          v74 = (unsigned __int8)v92;
          v78 = v24;
          v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "preferredIpWithIPv6:", -[DLWDNSTunnel preferIPv6](self, "preferIPv6")));
          -[DLWLogger log:format:](
            v28,
            "log:format:",
            3,
            CFSTR("dns response cache expired => %d stale => %d, %@ => %@ "),
            v76,
            v74,
            v10,
            v29);
          v30 = v29;
          v24 = v78;
          objc_release(v30);
          objc_release(v28);
        }
        if ( -[DLWDNSTunnel supportsIPv6](self, "supportsIPv6") )
          v31 = -[DLWDNSTunnel preferIPv6](self, "preferIPv6");
        else
          v31 = 0;
        -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
          self,
          "invokeLookupBlock:onQueue:result:preferIPv6:state:",
          v12,
          v11,
          v20,
          v31,
          4);
        objc_msgSend(v20, "staleTTL");
        if ( HIBYTE(v92) != 1 || (unsigned __int8)v92 == 1 )
        {
          if ( (a4 & 0x40) == 0 )
            goto LABEL_19;
          v33 = v32 > 0.0;
          if ( (((unsigned int)objc_msgSend(v20, "hasEch") | v33 & v24) & 1) != 0 )
            goto LABEL_19;
        }
        if ( byte_100804E10 == 1 )
        {
          v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v34, "log:format:", 3, CFSTR("dns response cache needs refresh => %@"), v10);
          objc_release(v34);
        }
        objc_release(v12);
        v12 = 0;
      }
      objc_release(v20);
    }
    v35 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager lookupAddrressWithDomain:](v13, "lookupAddrressWithDomain:", v10));
    v20 = v35;
    if ( v35 )
    {
      if ( (unsigned int)objc_msgSend(v35, "isPtr") )
      {
        v77 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "queryValue"));
        v75 = v20;
        v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "queryCacheKeyForHost:", v10));
        v92 = 0;
        v37 = -[DLWRuleManager isLowPowerWakeActive](v13, "isLowPowerWakeActive");
        v38 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
        v39 = v38;
        if ( v37 )
          v40 = &v92;
        else
          v40 = 0;
        v79 = v36;
        v41 = objc_retainAutoreleasedReturnValue(
                -[DLWDNSContext resultForDomain:expired:stale:](
                  v38,
                  "resultForDomain:expired:stale:",
                  v36,
                  (char *)&v92 + 1,
                  v40));
        objc_release(v39);
        if ( v41 )
        {
          if ( byte_100804E10 == 1 )
          {
            v42 = v41;
            v43 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v73 = HIBYTE(v92);
            v72 = (unsigned __int8)v92;
            v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v42, "preferredIpWithIPv6:", -[DLWDNSTunnel preferIPv6](self, "preferIPv6")));
            -[DLWLogger log:format:](
              v43,
              "log:format:",
              3,
              CFSTR("dns response hosts ptr expired %d stale => %d, %@ => %@ "),
              v73,
              v72,
              v10,
              v44);
            objc_release(v44);
            v45 = v43;
            v41 = v42;
            objc_release(v45);
          }
          -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
            self,
            "invokeLookupBlock:onQueue:result:preferIPv6:state:",
            v12,
            v11,
            v41,
            -[DLWDNSTunnel preferIPv6](self, "preferIPv6"),
            4);
          v20 = v75;
          if ( HIBYTE(v92) != 1 || (v92 & 1) != 0 )
            goto LABEL_81;
          v46 = objc_retainAutoreleasedReturnValue(
                  +[DLWDNSQuery queryWithDelegate:host:](
                    &OBJC_CLASS___DLWDNSQuery,
                    "queryWithDelegate:host:",
                    self,
                    v79));
          if ( !v46 )
            goto LABEL_79;
        }
        else
        {
          v20 = v75;
          if ( ((unsigned int)objc_msgSend(v75, "hasAssignedDNSServers") & 1) == 0
            && (unsigned int)-[DLWDNSQuery isLocalFQDN](v77, "isLocalFQDN") )
          {
            -[DLWDNSTunnel resolveLocal:type:callbackQueue:block:](
              self,
              "resolveLocal:type:callbackQueue:block:",
              v77,
              1,
              v11,
              v12);
            objc_release(v79);
            v23 = v77;
            goto LABEL_18;
          }
          v65 = objc_retainAutoreleasedReturnValue(
                  +[DLWDNSQuery queryWithDelegate:host:](
                    &OBJC_CLASS___DLWDNSQuery,
                    "queryWithDelegate:host:",
                    self,
                    v79));
          v46 = v65;
          if ( !v65 )
          {
LABEL_79:
            v66 = objc_retainAutoreleasedReturnValue(objc_msgSend(v75, "servers"));
            v67 = self;
            v68 = v66;
            -[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:](
              v67,
              "queryWithHost:servers:cacheKey:options:callbackQueue:block:",
              v77);
            objc_release(v68);
            goto LABEL_80;
          }
          -[DLWDNSQuery transferBlock:queue:](v65, "transferBlock:queue:", v12, v11);
        }
LABEL_80:
        objc_release(v46);
LABEL_81:
        objc_release(v41);
        objc_release(v79);
        v23 = v77;
        goto LABEL_18;
      }
      if ( (unsigned int)objc_msgSend(v20, "isScript") )
      {
        if ( byte_100804E10 == 1 )
        {
          v47 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v48 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "value"));
          -[DLWLogger log:format:](v47, "log:format:", 3, CFSTR("dns response hosts script %@ => %@"), v10, v48);
          objc_release(v48);
          objc_release(v47);
        }
        v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "value"));
        v50 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager DNSScriptWithName:](v13, "DNSScriptWithName:", v49));
        objc_release(v49);
        if ( !v50 )
          goto LABEL_19;
        if ( byte_100804E10 == 1 )
        {
          v51 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v80 = objc_retainAutoreleasedReturnValue(objc_msgSend(v50, "scriptPath"));
          -[DLWLogger log:format:](v51, "log:format:", 3, CFSTR("dns response hosts script %@ => %@ "), v10, v80);
          objc_release(v80);
          objc_release(v51);
        }
        v81 = objc_retainAutoreleasedReturnValue(+[DLWDNSMessage messageWithDomain:](&OBJC_CLASS___DLWDNSMessage, "messageWithDomain:", v10));
        -[DLWDNSMessage setType:](v81, "setType:", 1);
        v52 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
        v85[0] = _NSConcreteStackBlock;
        v85[1] = 3254779904LL;
        v85[2] = sub_1000E1C58;
        v85[3] = &unk_10071B558;
        v86 = objc_retain(v10);
        v90 = objc_retain(v12);
        v87 = self;
        v88 = objc_retain(v11);
        v89 = v50;
        v91 = a4;
        v53 = (DLWLogger *)objc_retain(v50);
        v22 = v81;
        v54 = objc_unsafeClaimAutoreleasedReturnValue(-[DLWLogger evaluateWithQueue:request:done:](v53, "evaluateWithQueue:request:done:", v52, v81, v85));
        objc_release(v52);
        objc_release(v89);
        objc_release(v88);
        objc_release(v90);
        v55 = v86;
LABEL_85:
        objc_release(v55);
        objc_release(v53);
        goto LABEL_17;
      }
      if ( (unsigned int)objc_msgSend(v20, "isIP") )
      {
        v60 = -[DLWDNSTunnel preferIPv6](self, "preferIPv6");
        v62 = -[DLWDNSTunnel supportsIPv6](self, "supportsIPv6") & ((unsigned int)a4 >> 1) | v60;
        if ( v12 )
        {
          v22 = (DLWDNSMessage *)objc_opt_new(&OBJC_CLASS___DLWDNSResult, v61);
          v63 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "ipWithType:", 28));
          -[DLWDNSMessage setIp6:](v22, "setIp6:", v63);
          objc_release(v63);
          v64 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "ipWithType:", 1));
          -[DLWDNSMessage setIp4:](v22, "setIp4:", v64);
          objc_release(v64);
        }
        else
        {
          v22 = 0;
        }
        -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
          self,
          "invokeLookupBlock:onQueue:result:preferIPv6:state:",
          v12,
          v11,
          v22,
          v62 & 1,
          6);
        if ( byte_100804E10 != 1 )
          goto LABEL_17;
        v53 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v69 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "value"));
        -[DLWLogger log:format:](v53, "log:format:", 3, CFSTR("dns response hosts map %@ value => %@"), v10, v69);
        v55 = v69;
        goto LABEL_85;
      }
      v56 = objc_retainAutoreleasedReturnValue(+[DLWDNSQuery queryWithDelegate:host:](&OBJC_CLASS___DLWDNSQuery, "queryWithDelegate:host:", self, v10));
      if ( v56 )
        goto LABEL_77;
      if ( !(unsigned int)objc_msgSend(v20, "isServer") )
      {
        v71 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "value"));
        -[DLWDNSTunnel queryWithHost:server:options:callbackQueue:block:](
          self,
          "queryWithHost:server:options:callbackQueue:block:",
          v10,
          v71,
          a4,
          v11,
          v12);
        goto LABEL_95;
      }
      v70 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "servers"));
LABEL_94:
      v71 = v70;
      -[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:](
        self,
        "queryWithHost:servers:cacheKey:options:callbackQueue:block:",
        v10,
        v70,
        0,
        a4,
        v11,
        v12);
LABEL_95:
      objc_release(v71);
      goto LABEL_97;
    }
    if ( (unsigned int)objc_msgSend(v10, "isLocalFQDN") )
    {
      -[DLWDNSTunnel resolveLocal:type:callbackQueue:block:](
        self,
        "resolveLocal:type:callbackQueue:block:",
        v10,
        1,
        v11,
        v12);
      goto LABEL_19;
    }
    v56 = objc_retainAutoreleasedReturnValue(+[DLWDNSQuery queryWithDelegate:host:](&OBJC_CLASS___DLWDNSQuery, "queryWithDelegate:host:", self, v10));
    if ( v56 )
    {
LABEL_77:
      -[DLWDNSQuery transferBlock:queue:](v56, "transferBlock:queue:", v12, v11);
LABEL_97:
      v23 = v56;
      goto LABEL_18;
    }
    if ( (a4 & 0x80) != 0 )
    {
      v59 = CFSTR("system");
    }
    else
    {
      v57 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel directServers](self, "directServers"));
      v82 = -[NSMutableSet count](v57, "count");
      objc_release(v57);
      if ( !v82
        || (a4 & 4) == 0
        && ((a4 & 0x20) == 0
         || (v58 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfDomain:](v13, "routingRuleOfDomain:", v10)),
             v83 = (unsigned __int8)objc_msgSend(v58, "isDomainDirect"),
             objc_release(v58),
             (v83 & 1) == 0)) )
      {
        if ( -[DLWRuleManager isDNSDirectSystem](v13, "isDNSDirectSystem") )
        {
          v59 = CFSTR("system");
          if ( (a4 & 4) != 0 )
            goto LABEL_92;
          if ( (a4 & 0x20) != 0 )
          {
            v84 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager routingRuleOfDomain:](v13, "routingRuleOfDomain:", v10));
            if ( !(unsigned int)objc_msgSend(v84, "isDomainDirect") )
              v59 = 0;
            objc_release(v84);
            goto LABEL_92;
          }
        }
        v59 = 0;
        goto LABEL_92;
      }
      v59 = CFSTR("$direct");
    }
LABEL_92:
    if ( !-[__CFString length](v59, "length") )
    {
      -[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:](
        self,
        "queryWithHost:servers:cacheKey:options:callbackQueue:block:",
        v10,
        0,
        0,
        a4,
        v11,
        v12);
      goto LABEL_97;
    }
    v93 = v59;
    v70 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v93, 1));
    goto LABEL_94;
  }
  if ( byte_100804E10 == 1 )
  {
    v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns tunnel invalid host lookup"));
    objc_release(v17);
  }
  -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
    self,
    "invokeLookupBlock:onQueue:result:preferIPv6:state:",
    v12,
    v11,
    0,
    0,
    7);
LABEL_21:
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}