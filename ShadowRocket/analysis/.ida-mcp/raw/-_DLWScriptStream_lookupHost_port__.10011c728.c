// -[DLWScriptStream lookupHost:port:] @ 0x10011c728
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWScriptStream lookupHost:port:](DLWScriptStream *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x27
  NSString *v6; // x19
  __int64 v7; // x19
  DLWLogger *v8; // x22
  const __CFString *v9; // x28
  NSNumber *v10; // x23
  NSString *v11; // x0
  NSString *v12; // x24
  const __CFString *v13; // x27
  NSString *v14; // x0
  NSString *v15; // x25
  const __CFString *v16; // x21
  NSString *v17; // x26
  __int64 v18; // x8
  DLWRuleManager *v19; // x23
  id v20; // x22
  DLWLogger *v21; // x23
  const __CFString *v22; // x21
  NSNumber *v23; // x24
  NSString *v24; // x23
  DLWLogger *v25; // x23
  const __CFString *v26; // x21
  NSNumber *v27; // x24
  DLWSocketAddress *v28; // x23
  DLWBackend *v29; // x24
  DLWServer *v30; // x25
  unsigned int v31; // w26
  DLWBackend *v32; // x24
  DLWServer *v33; // x25
  OS_dispatch_queue *v34; // x20
  NSString *v35; // x23
  NSString *v36; // x22
  __int16 v37; // w21
  __int64 v38; // x24
  DLWBackend *v39; // x25
  DLWServer *v40; // x26
  unsigned int v41; // w27
  id v42; // x25
  DLWChainSocket *v43; // x25
  int v44; // w26
  id v45; // x24
  DLWLogger *v46; // x25
  const __CFString *v47; // x21
  NSNumber *v48; // x26
  id v49; // x0
  __int64 v50; // x8
  id v51; // x27
  void *v52; // x0
  unsigned int v53; // w0
  NSString *v54; // x0
  NSString *v55; // x24
  DLWBackend *v56; // x25
  DLWServer *v57; // x26
  unsigned int v58; // w27
  DLWBackend *v59; // x26
  DLWServer *v60; // x27
  DLWDNSTunnel *v61; // x26
  OS_dispatch_queue *v62; // x20
  NSString *v63; // x0
  NSString *v64; // x0
  DLWLogger *v65; // x19
  const __CFString *v66; // x22
  NSNumber *v67; // x21
  __int64 v68; // [xsp+18h] [xbp-108h]
  const __CFString *v69; // [xsp+20h] [xbp-100h]
  const __CFString *v70; // [xsp+20h] [xbp-100h]
  NSString *v71; // [xsp+38h] [xbp-E8h]
  _QWORD v72[4]; // [xsp+40h] [xbp-E0h] BYREF
  id v73; // [xsp+60h] [xbp-C0h]
  id v74; // [xsp+68h] [xbp-B8h] BYREF
  __int16 v75; // [xsp+70h] [xbp-B0h]
  id v76; // [xsp+78h] [xbp-A8h] BYREF
  _QWORD v77[4]; // [xsp+80h] [xbp-A0h] BYREF
  id v78; // [xsp+A0h] [xbp-80h]
  id v79; // [xsp+A8h] [xbp-78h]
  id v80; // [xsp+B0h] [xbp-70h] BYREF
  __int16 v81; // [xsp+B8h] [xbp-68h]
  id location[2]; // [xsp+C0h] [xbp-60h] BYREF

  v4 = a4;
  v6 = (NSString *)objc_retain(a3);
  if ( -[DLWScriptStream shouldIgnoreAsyncCallback](self, "shouldIgnoreAsyncCallback") )
    goto LABEL_73;
  if ( byte_100804E10 == 1 )
  {
    v71 = v6;
    v7 = v4;
    v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v9 = CFSTR("tcp");
    else
      v9 = CFSTR("proxy");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    v11 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
    v12 = v11;
    if ( v11 )
      v13 = (const __CFString *)v11;
    else
      v13 = CFSTR("<null>");
    v14 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
    v15 = v14;
    if ( v14 )
      v16 = (const __CFString *)v14;
    else
      v16 = CFSTR("<null>");
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
      v69 = v13;
      v4 = v7;
      v18 = v7;
      v6 = v71;
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> lookup host => %@:%hu domain => %@ host => %@ ip => %@"),
        v9,
        v10,
        v71,
        v18,
        v69,
        v16,
        v17);
      objc_release(v17);
    }
    else
    {
      v68 = v7;
      v70 = v13;
      v4 = v7;
      v6 = v71;
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("%@ stream <%@> lookup host => %@:%hu domain => %@ host => %@ ip => %@"),
        v9,
        v10,
        v71,
        v68,
        v70,
        v16,
        CFSTR("<null>"));
    }
    objc_release(v15);
    objc_release(v12);
    objc_release(v10);
    objc_release(v8);
  }
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  if ( !-[DLWScriptStream isTcpStream](self, "isTcpStream")
    || ((unsigned __int16)-[DLWBaseStream flags](self, "flags") & 0xA000) != 0 )
  {
    if ( v6 )
      goto LABEL_19;
    goto LABEL_67;
  }
  if ( -[DLWScriptStream isIPDestination](self, "isIPDestination") )
  {
    v35 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v36 = v6;
  }
  else
  {
    v53 = -[DLWScriptStream isAliasName](self, "isAliasName");
    if ( v6 && !v53 )
    {
LABEL_19:
      -[DLWScriptStream setConnectTime:](self, "setConnectTime:", CFAbsoluteTimeGetCurrent());
      v19 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v20 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v19, "resolvePtrWithDomain:", v6));
      objc_release(v19);
      if ( v20 )
      {
        if ( byte_100804E10 == 1 )
        {
          v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
            v22 = CFSTR("tcp");
          else
            v22 = CFSTR("proxy");
          v23 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          -[DLWLogger log:format:](
            v21,
            "log:format:",
            3,
            CFSTR("%@ stream <%@> config resolve host => %@ ptr => %@"),
            v22,
            v23,
            v6,
            v20);
          objc_release(v23);
          objc_release(v21);
        }
        v24 = (NSString *)objc_retain(v20);
        objc_release(v6);
        v6 = v24;
      }
      if ( -[DLWScriptStream connectToTailscaleHostIfNeeded:port:](self, "connectToTailscaleHostIfNeeded:port:", v6, v4) )
        goto LABEL_60;
      if ( byte_100804E10 == 1 )
      {
        v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
          v26 = CFSTR("tcp");
        else
          v26 = CFSTR("proxy");
        v27 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
        -[DLWLogger log:format:](
          v25,
          "log:format:",
          3,
          CFSTR("%@ stream <%@> connect stream host => %@ port => %hu"),
          v26,
          v27,
          v6,
          v4);
        objc_release(v27);
        objc_release(v25);
      }
      v28 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v6, v4));
      if ( v28 )
      {
        v29 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
        v30 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v29, "server"));
        v31 = -[DLWServer supportsRemoteECH](v30, "supportsRemoteECH");
        objc_release(v30);
        objc_release(v29);
        if ( v31 )
        {
          objc_initWeak(location, self);
          v32 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
          v33 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v32, "server"));
          v34 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
          v77[0] = _NSConcreteStackBlock;
          v77[1] = 3254779904LL;
          v77[2] = sub_10011D030;
          v77[3] = &unk_100718F50;
          objc_copyWeak(&v80, location);
          v78 = objc_retain(v28);
          v79 = objc_retain(v6);
          v81 = v4;
          -[DLWServer prepareRemoteECHWithQueue:block:](v33, "prepareRemoteECHWithQueue:block:", v34, v77);
          objc_release(v34);
          objc_release(v33);
          objc_release(v32);
          objc_release(v79);
          objc_release(v78);
          objc_destroyWeak(&v80);
          objc_destroyWeak(location);
LABEL_59:
          objc_release(v28);
LABEL_60:
          objc_release(v20);
          goto LABEL_73;
        }
        v43 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
        v76 = 0;
        v44 = -[DLWChainSocket connectToAddress:withTimeout:error:](
                v43,
                "connectToAddress:withTimeout:error:",
                v28,
                &v76,
                5.0);
        v45 = objc_retain(v76);
        objc_release(v43);
        if ( (v44 & 1) == 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v46 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
              v47 = CFSTR("tcp");
            else
              v47 = CFSTR("proxy");
            v48 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
            v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v45, "localizedDescription"));
            v50 = v4;
            v51 = v49;
            -[DLWLogger log:format:](
              v46,
              "log:format:",
              0,
              CFSTR("%@ stream <%@> fail to connect to host %@:%hu error => %@"),
              v47,
              v48,
              v6,
              v50,
              v49);
            objc_release(v51);
            objc_release(v48);
            objc_release(v46);
          }
          -[DLWScriptStream close](self, "close");
        }
        v52 = v45;
      }
      else
      {
        v37 = v4;
        if ( ((unsigned __int16)-[DLWBaseStream flags](self, "flags") & 0x2000) != 0 )
          v38 = 10;
        else
          v38 = 4;
        v39 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
        v40 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v39, "server"));
        v41 = -[DLWServer supportsECH](v40, "supportsECH");
        objc_release(v40);
        objc_release(v39);
        if ( v41 )
        {
          v42 = 0;
          v38 |= 0x40uLL;
        }
        else
        {
          v56 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
          v57 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v56, "server"));
          v58 = -[DLWServer supportsRemoteECH](v57, "supportsRemoteECH");
          objc_release(v57);
          objc_release(v56);
          if ( v58 )
          {
            v59 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream backend](self, "backend"));
            v60 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](v59, "server"));
            v42 = objc_retainAutoreleasedReturnValue(-[DLWServer serverECH](v60, "serverECH"));
            objc_release(v60);
            objc_release(v59);
          }
          else
          {
            v42 = 0;
          }
        }
        objc_initWeak(location, self);
        v61 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
        v62 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
        v72[0] = _NSConcreteStackBlock;
        v72[1] = 3254779904LL;
        v72[2] = sub_10011D198;
        v72[3] = &unk_100719C48;
        objc_copyWeak(&v74, location);
        v73 = objc_retain(v6);
        v75 = v37;
        -[DLWDNSTunnel lookup:options:ech:queue:block:](v61, "lookup:options:ech:queue:block:", v73, v38, v42, v62, v72);
        objc_release(v62);
        objc_release(v61);
        objc_release(v73);
        objc_destroyWeak(&v74);
        objc_destroyWeak(location);
        v52 = v42;
      }
      objc_release(v52);
      goto LABEL_59;
    }
    v54 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
    v36 = v54;
    if ( v54 )
    {
      v35 = objc_retain(v54);
      v55 = v6;
    }
    else
    {
      v63 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
      v55 = v63;
      if ( v63 )
        v64 = objc_retain(v63);
      else
        v64 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
      v35 = v64;
      objc_release(v6);
    }
    objc_release(v55);
  }
  objc_release(v36);
  v6 = v35;
  if ( v35 )
    goto LABEL_19;
LABEL_67:
  if ( byte_100804E10 == 1 )
  {
    v65 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    if ( -[DLWScriptStream isTcpStream](self, "isTcpStream") )
      v66 = CFSTR("tcp");
    else
      v66 = CFSTR("proxy");
    v67 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
    -[DLWLogger log:format:](v65, "log:format:", 3, CFSTR("%@ stream <%@> close stream error => no host"), v66, v67);
    objc_release(v67);
    objc_release(v65);
  }
  -[DLWScriptStream close](self, "close");
  v6 = 0;
LABEL_73:
  objc_release(v6);
}
