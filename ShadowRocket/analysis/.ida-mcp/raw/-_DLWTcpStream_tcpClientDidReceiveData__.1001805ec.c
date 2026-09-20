// -[DLWTcpStream tcpClientDidReceiveData:] @ 0x1001805ec
void __cdecl -[DLWTcpStream tcpClientDidReceiveData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPParser *v5; // x21
  unsigned int v6; // w22
  DLWHTTPParser *v7; // x21
  unsigned __int16 v8; // w22
  DLWHTTPParser *v9; // x23
  void *v10; // x21
  unsigned __int8 v11; // w0
  void *v12; // x22
  unsigned int v13; // w0
  DLWLogger *v14; // x21
  NSNumber *v15; // x22
  DLWTLSSniffer *v16; // x21
  DLWTLSSniffer *v17; // x22
  void *v18; // x21
  DLWLogger *v19; // x21
  NSNumber *v20; // x22
  NSString *v21; // x23
  DLWTLSSniffer *v22; // x24
  id v23; // x25
  DLWTLSSniffer *v24; // x21
  id v25; // x22
  unsigned int v26; // w21
  int v27; // w26
  int v28; // w21
  NSString *v29; // x21
  unsigned __int8 v30; // w22
  DLWLogger *v31; // x21
  NSNumber *v32; // x22
  NSString *v33; // x23
  __int64 v34; // x27
  id v35; // x21
  NSString *v36; // x21
  NSUInteger v37; // x22
  __int64 v38; // x1
  void *v39; // x21
  int v40; // w0
  DLWLogger *v41; // x22
  NSNumber *v42; // x23
  NSString *v43; // x24
  void *v44; // x25
  void *v45; // x22
  DLWTcpStream *v46; // x0
  __int64 v47; // x2
  DLWLogger *v48; // x22
  NSNumber *v49; // x23
  NSString *v50; // x24
  __int64 v51; // x24
  NSString *v52; // x25
  id v53; // x20
  void *v54; // x0
  _QWORD v55[4]; // [xsp+30h] [xbp-80h] BYREF
  id v56; // [xsp+50h] [xbp-60h]
  int v57; // [xsp+58h] [xbp-58h]

  v4 = objc_retain(a3);
  -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v6 = -[DLWHTTPParser type](v5, "type");
  objc_release(v5);
  if ( v6 == 2 )
  {
    v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
    -[DLWHTTPParser setType:](v7, "setType:", 1);
    objc_release(v7);
    -[DLWTcpStream setPipeline:](self, "setPipeline:", (~-[DLWBaseStream flags](self, "flags") & 0x848) == 0);
  }
  -[DLWTcpStream setAckLength:](
    self,
    "setAckLength:",
    (char *)objc_msgSend(v4, "length") + -[DLWTcpStream ackLength](self, "ackLength"));
  if ( (-[DLWBaseStream flags](self, "flags") & 0x4000) != 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      -[DLWLogger log:format:](v14, "log:format:", 3, CFSTR("tcp stream <%@> reject drop proxy request"), v15);
      objc_release(v15);
      objc_release(v14);
    }
    -[DLWTcpStream cancelTimer](self, "cancelTimer");
LABEL_12:
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", objc_msgSend(v4, "length"));
    goto LABEL_46;
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 0x800000) != 0 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream tlsSniffer](self, "tlsSniffer"));
    objc_release(v16);
    if ( v16 )
    {
      v17 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream tlsSniffer](self, "tlsSniffer"));
      v18 = (void *)-[DLWTLSSniffer parseBytes:length:](
                      v17,
                      "parseBytes:length:",
                      objc_msgSend(objc_retainAutorelease(v4), "bytes"),
                      objc_msgSend(v4, "length"));
      objc_release(v17);
      if ( (int)v18 >= 1 )
      {
        if ( byte_100804E10 == 1 )
        {
          v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v20 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v21 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream tlsSniffer](self, "tlsSniffer"));
          v23 = objc_retainAutoreleasedReturnValue(-[DLWTLSSniffer domain](v22, "domain"));
          -[DLWLogger log:format:](
            v19,
            "log:format:",
            3,
            CFSTR("tcp stream <%@> tls sniffer catch domain %@ => %@"),
            v20,
            v21,
            v23);
          objc_release(v23);
          objc_release(v22);
          objc_release(v21);
          objc_release(v20);
          objc_release(v19);
        }
        v24 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream tlsSniffer](self, "tlsSniffer"));
        v25 = objc_retainAutoreleasedReturnValue(-[DLWTLSSniffer domain](v24, "domain"));
        -[DLWScriptStream setDomain:](self, "setDomain:", v25);
        objc_release(v25);
        objc_release(v24);
        -[DLWScriptStream setIsAliasName:](self, "setIsAliasName:", 0);
        -[DLWTcpStream setTlsSniffer:](self, "setTlsSniffer:", 0);
        -[DLWTcpStream matchRequestWithState:](self, "matchRequestWithState:", 2);
        goto LABEL_41;
      }
      if ( ((unsigned int)v18 & 0x80000000) != 0 )
      {
        if ( byte_100804E10 == 1 )
        {
          v48 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v49 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v50 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
          -[DLWLogger log:format:](
            v48,
            "log:format:",
            3,
            CFSTR("tcp stream <%@> tls sniffer fail %@ => %d"),
            v49,
            v50,
            v18);
          objc_release(v50);
          objc_release(v49);
          objc_release(v48);
        }
        -[DLWTcpStream setTlsSniffer:](self, "setTlsSniffer:", 0);
        goto LABEL_41;
      }
LABEL_31:
      -[DLWTcpStream resumeTimer](self, "resumeTimer");
LABEL_41:
      -[DLWTcpStream processLocalData:](self, "processLocalData:", v4);
      goto LABEL_46;
    }
    -[DLWTcpStream processPipelineLocalData:](self, "processPipelineLocalData:", v4);
    goto LABEL_46;
  }
  v8 = (unsigned __int16)-[DLWBaseStream flags](self, "flags");
  v9 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v10 = -[DLWHTTPParser parseData:](v9, "parseData:", v4);
  objc_release(v9);
  v11 = (unsigned __int8)-[DLWBaseStream flags](self, "flags");
  if ( (v8 & 0x400) != 0 )
  {
    if ( (v11 & 4) != 0 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800000);
      v35 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream combineRequestData:parsedLength:](self, "combineRequestData:parsedLength:", v4, v10));
      objc_release(v4);
      -[DLWTcpStream parseHTTPProxyRequestWithData:](self, "parseHTTPProxyRequestWithData:", v35);
      v4 = v35;
      goto LABEL_46;
    }
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    goto LABEL_12;
  }
  if ( (v11 & 4) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800000);
    v26 = -[DLWBaseStream flags](self, "flags");
    if ( (v26 & 0x4000000) == 0 )
    {
      -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x4000000);
      -[DLWTcpStream cancelTimer](self, "cancelTimer");
    }
    v27 = v26 & 0x4000000;
    v28 = *((unsigned __int16 *)-[DLWTcpStream pcb](self, "pcb") + 39);
    if ( v28 != -[DLWScriptStream port](self, "port") )
    {
      v29 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
      v30 = -[NSString isFakeIp](v29, "isFakeIp");
      objc_release(v29);
      if ( (v30 & 1) == 0 )
        -[DLWScriptStream setPort:](self, "setPort:", *((unsigned __int16 *)-[DLWTcpStream pcb](self, "pcb") + 39));
    }
    if ( byte_100804E10 == 1 )
    {
      v31 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v32 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
      v33 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
      if ( -[DLWTcpStream pcb](self, "pcb") )
        v34 = *((unsigned __int16 *)-[DLWTcpStream pcb](self, "pcb") + 39);
      else
        v34 = 0;
      v51 = -[DLWScriptStream port](self, "port");
      v52 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
      -[DLWLogger log:format:](
        v31,
        "log:format:",
        3,
        CFSTR("tcp stream <%@> tun http request => %@, %d <-> %hu => %@"),
        v32,
        v33,
        v34,
        v51,
        v52);
      objc_release(v52);
      objc_release(v33);
      objc_release(v32);
      objc_release(v31);
    }
    -[DLWScriptStream setProtocol:](self, "setProtocol:", CFSTR("HTTP"));
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    v55[0] = _NSConcreteStackBlock;
    v55[1] = 3254779904LL;
    v55[2] = sub_100180E30;
    v55[3] = &unk_10071B7B0;
    v56 = objc_retain(self);
    v57 = v27;
    v53 = objc_retain(v56);
    objc_msgSend(v53, "asyncMatchRuleWithBlock:", v55);
    objc_release(v56);
    v54 = v53;
    goto LABEL_45;
  }
  v12 = objc_msgSend(v4, "length");
  v13 = -[DLWBaseStream flags](self, "flags");
  if ( v10 == v12 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", v13 | 0x10000000);
    goto LABEL_31;
  }
  -[DLWBaseStream setFlags:](self, "setFlags:", v13 | 0x800000);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xEFFFFFFF);
  -[DLWTcpStream processLocalData:](self, "processLocalData:", v4);
  v36 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream domain](self, "domain"));
  v37 = -[NSString length](v36, "length");
  objc_release(v36);
  if ( !v37 )
  {
    v39 = (void *)objc_opt_new(&OBJC_CLASS___DLWTLSSniffer, v38);
    v40 = (unsigned int)objc_msgSend(
                          v39,
                          "parseBytes:length:",
                          objc_msgSend(objc_retainAutorelease(v4), "bytes"),
                          objc_msgSend(v4, "length"));
    if ( v40 )
    {
      if ( v40 < 1 )
      {
        v46 = self;
        v47 = 0;
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v41 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v42 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream uuid](self, "uuid"));
          v43 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
          v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v39, "domain"));
          -[DLWLogger log:format:](
            v41,
            "log:format:",
            3,
            CFSTR("tcp stream <%@> tls sniffer catch domain %@ => %@"),
            v42,
            v43,
            v44);
          objc_release(v44);
          objc_release(v43);
          objc_release(v42);
          objc_release(v41);
        }
        v45 = objc_retainAutoreleasedReturnValue(objc_msgSend(v39, "domain"));
        -[DLWScriptStream setDomain:](self, "setDomain:", v45);
        objc_release(v45);
        -[DLWScriptStream setIsAliasName:](self, "setIsAliasName:", 0);
        v46 = self;
        v47 = 2;
      }
      -[DLWTcpStream matchRequestWithState:](v46, "matchRequestWithState:", v47);
    }
    else
    {
      -[DLWTcpStream setTlsSniffer:](self, "setTlsSniffer:", v39);
      -[DLWTcpStream resumeTimer](self, "resumeTimer");
    }
    v54 = v39;
LABEL_45:
    objc_release(v54);
  }
LABEL_46:
  objc_release(v4);
}
