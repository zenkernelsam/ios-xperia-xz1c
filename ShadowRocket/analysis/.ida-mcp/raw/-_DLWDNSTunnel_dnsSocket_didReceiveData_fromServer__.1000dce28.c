// -[DLWDNSTunnel dnsSocket:didReceiveData:fromServer:] @ 0x1000dce28 size=0x11ec
void __cdecl -[DLWDNSTunnel dnsSocket:didReceiveData:fromServer:](DLWDNSTunnel *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x19
  u_char *v9; // x26
  void *v10; // x21
  unsigned int v11; // w24
  __int64 id; // x25
  DLWLogger *v13; // x21
  DLWDNSQuery *v14; // x22
  res_9_ns_rr *p_dst; // x2
  NSString *v16; // x27
  const __CFString *v17; // x24
  int v18; // w20
  int *v19; // x0
  char *v20; // x23
  DLWLogger *v21; // x27
  __CFString *v22; // x20
  NSData *v23; // x24
  NSUInteger v24; // x27
  NSData *v25; // x24
  void *v26; // x28
  NSData *v27; // x27
  unsigned __int8 v28; // w28
  DLWLogger *v29; // x27
  u_int16_t type; // w23
  int v31; // w24
  unsigned int v32; // w0
  int v33; // w27
  u_int16_t v34; // w20
  u_char *rdata; // x28
  __int64 v36; // x8
  id v37; // x0
  void *v38; // x20
  void *v39; // x25
  void *v40; // x27
  void *v41; // x28
  void *v42; // x27
  DLWDNSResult *v43; // x25
  void *v44; // x25
  void *v45; // x27
  void *v46; // x28
  void *v47; // x27
  DLWDNSResult *v48; // x25
  void *v49; // x25
  void *v50; // x27
  void *v51; // x25
  DLWDNSResult *v52; // x27
  CFAbsoluteTime v53; // d8
  DLWDNSResult *v54; // x25
  DLWDNSContext *v55; // x25
  DLWDNSResult *v56; // x27
  __CFString *v57; // x0
  __CFString *v58; // x28
  __CFString *v59; // x3
  NSData *v60; // x0
  unsigned __int64 v61; // x25
  signed int v62; // w28
  bool v63; // cc
  DLWLogger *v64; // x25
  int v65; // w8
  unsigned __int8 v66; // w25
  DLWLogger *v67; // x28
  unsigned int v68; // w25
  __int16 v69; // w25
  NSData *v70; // x25
  DLWLogger *v71; // x25
  DLWLogger *v72; // x25
  id v73; // x25
  NSData *v74; // x26
  DLWDNSContext *v75; // x25
  NSString *v76; // x0
  NSString *v77; // x26
  __CFString *v78; // x3
  NSString *v79; // x0
  DLWDNSContext *v80; // x0
  DLWLogger *v81; // x2
  __int64 v82; // x3
  void *v83; // x0
  __int64 v84; // x4
  DLWDNSResult *v85; // x25
  NSString *v86; // x26
  DLWDNSResult *v87; // x25
  NSString *v88; // x28
  DLWDNSResult *v89; // x0
  DLWDNSResult *v90; // x26
  NSString *v91; // x28
  __int64 v92; // x25
  unsigned __int64 v93; // x28
  DLWDNSContext *v94; // x25
  NSString *v95; // x0
  u_char *v96; // x24
  NSString *v97; // x26
  __CFString *v98; // x3
  NSString *v99; // x0
  DLWDNSContext *v100; // x0
  int v101; // w8
  NSString *v102; // x25
  DLWDNSResult *v103; // x25
  NSData *v104; // x26
  NSUInteger v105; // x28
  DLWLogger *v106; // x25
  DLWRuleManager *v107; // x25
  id v108; // x26
  DLWDNSContext *v109; // x25
  NSString *v110; // x0
  __CFString *v111; // x3
  DLWDNSContext *v112; // x0
  u_char *v113; // [xsp+18h] [xbp-DD8h]
  u_char *v114; // [xsp+18h] [xbp-DD8h]
  u_char *v115; // [xsp+18h] [xbp-DD8h]
  unsigned int v116; // [xsp+20h] [xbp-DD0h]
  unsigned int v117; // [xsp+20h] [xbp-DD0h]
  unsigned int v118; // [xsp+20h] [xbp-DD0h]
  unsigned int v119; // [xsp+20h] [xbp-DD0h]
  bool v120; // [xsp+24h] [xbp-DCCh]
  int v121; // [xsp+28h] [xbp-DC8h]
  NSData *v122; // [xsp+28h] [xbp-DC8h]
  int v123; // [xsp+28h] [xbp-DC8h]
  unsigned int v124; // [xsp+30h] [xbp-DC0h]
  unsigned __int16 v125; // [xsp+30h] [xbp-DC0h]
  int v126; // [xsp+34h] [xbp-DBCh]
  DLWDNSTunnel *v127; // [xsp+38h] [xbp-DB8h]
  __CFString *v128; // [xsp+40h] [xbp-DB0h]
  u_int32_t ttl; // [xsp+4Ch] [xbp-DA4h]
  _OWORD v130[5]; // [xsp+50h] [xbp-DA0h] BYREF
  _OWORD v131[5]; // [xsp+A0h] [xbp-D50h] BYREF
  res_9_ns_msg v132; // [xsp+F0h] [xbp-D00h] BYREF
  _BYTE __src[1048]; // [xsp+140h] [xbp-CB0h] BYREF
  char v134[1025]; // [xsp+55Fh] [xbp-891h] BYREF
  res_9_ns_rr __dst; // [xsp+960h] [xbp-490h] BYREF

  v8 = objc_retain(a4);
  v9 = (u_char *)objc_retain(a5);
  bzero(v134, 0x401u);
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(a3, "dnsServer"));
  v11 = (unsigned int)objc_msgSend(v10, "isPlain");
  objc_release(v10);
  if ( (sub_1000A2840(objc_msgSend(objc_retainAutorelease(v8), "bytes"), objc_msgSend(v8, "length"), &v132) & 0x80000000) != 0 )
  {
    if ( byte_100804E10 != 1 )
    {
      v22 = &stru_100735290;
      goto LABEL_151;
    }
    v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v19 = __error();
    v20 = strerror(*v19);
    v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "base64EncodedStringWithOptions:", 4));
    -[DLWLogger log:format:](
      v13,
      "log:format:",
      0,
      CFSTR("dns tunnel receive data ns_initparse error => %s, data => %@"),
      v20,
      v14);
LABEL_14:
    v22 = &stru_100735290;
    goto LABEL_150;
  }
  id = v132._id;
  v13 = objc_retainAutoreleasedReturnValue(
          +[DLWDNSQuery queryWithDelegate:queryId:resolve:](
            &OBJC_CLASS___DLWDNSQuery,
            "queryWithDelegate:queryId:resolve:",
            self,
            v132._id,
            0));
  v14 = objc_retainAutoreleasedReturnValue(
          +[DLWDNSQuery queryWithDelegate:queryId:resolve:](
            &OBJC_CLASS___DLWDNSQuery,
            "queryWithDelegate:queryId:resolve:",
            self,
            id,
            1));
  if ( !((unsigned __int64)v13 | (unsigned __int64)v14) )
  {
    if ( byte_100804E10 == 1 )
    {
      v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v21, "log:format:", 3, CFSTR("dns query <%u> cancel from %@"), id, v9);
      v22 = &stru_100735290;
      goto LABEL_149;
    }
    goto LABEL_14;
  }
  v124 = v11;
  if ( v132._counts[0] || ((unsigned int)-[DLWLogger mdns](v13, "mdns") & 1) == 0 )
  {
    *(res_9_ns_msg *)__src = v132;
    if ( -[DLWDNSTunnel parseRecord:record:section:](self, "parseRecord:record:section:", __src, &__dst, 0) )
      goto LABEL_6;
  }
  if ( (unsigned int)-[DLWLogger mdns](v13, "mdns") )
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWLogger payload](v13, "payload"));
    v24 = -[NSData length](v23, "length");
    objc_release(v23);
    if ( v24 )
    {
      bzero(__src, 0x418u);
      v25 = objc_retainAutoreleasedReturnValue(-[DLWLogger payload](v13, "payload"));
      v26 = -[NSData bytes](objc_retainAutorelease(v25), "bytes");
      v27 = objc_retainAutoreleasedReturnValue(-[DLWLogger payload](v13, "payload"));
      if ( (unsigned int)sub_1000A2840(v26, -[NSData length](v27, "length"), v131) )
      {
        objc_release(v27);
        objc_release(v25);
      }
      else
      {
        v130[2] = v131[2];
        v130[3] = v131[3];
        v130[4] = v131[4];
        v130[0] = v131[0];
        v130[1] = v131[1];
        v28 = -[DLWDNSTunnel parseRecord:record:section:](self, "parseRecord:record:section:", v130, __src, 0);
        objc_release(v27);
        objc_release(v25);
        if ( (v28 & 1) != 0 )
        {
          memcpy(&__dst, __src, sizeof(__dst));
LABEL_6:
          if ( __dst.name[0] )
            p_dst = &__dst;
          else
            p_dst = (res_9_ns_rr *)".";
          v16 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", p_dst));
          v17 = objc_retainAutoreleasedReturnValue(-[NSString lowercaseString](v16, "lowercaseString"));
          objc_release(v16);
          v18 = 1;
          goto LABEL_24;
        }
      }
    }
    v18 = 0;
    v17 = &stru_100735290;
  }
  else
  {
    v18 = 0;
    v17 = &stru_100735290;
  }
LABEL_24:
  v127 = self;
  if ( byte_100804E10 == 1 )
  {
    v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v29, "log:format:", 3, CFSTR("dns query <%u> response %@ from %@"), id, v17, v9);
    objc_release(v29);
  }
  v128 = (__CFString *)v17;
  if ( v18 )
    type = __dst.type;
  else
    type = 0;
  v31 = v132._counts[1];
  v32 = -[DLWDNSTunnel verbose](v127, "verbose");
  v126 = v32 | (unsigned __int8)byte_100804E10;
  if ( !v31 )
  {
    LODWORD(rdata) = 0;
    v120 = 0;
    ttl = 60;
    v34 = type;
    goto LABEL_79;
  }
  v33 = 0;
  ttl = 60;
  v34 = type;
  while ( 1 )
  {
    if ( res_9_ns_parserr(&v132, ns_s_an, v33, &__dst) )
      goto LABEL_46;
    v34 = __dst.type;
    if ( type )
    {
      if ( __dst.type != type )
        goto LABEL_46;
    }
    rdata = (u_char *)__dst.rdata;
    ttl = __dst.ttl;
    if ( __dst.type <= 0xEu )
    {
      if ( __dst.type > 1u )
      {
        if ( __dst.type == 2 || __dst.type == 5 || __dst.type == 12 )
        {
          v36 = 0;
LABEL_76:
          if ( res_9_ns_name_uncompress(v132._msg, v132._eom, &__dst.rdata[v36], v134, 0x401u) <= 0 )
            bzero(v134, 0x401u);
        }
LABEL_78:
        LODWORD(rdata) = 0;
        v120 = 0;
        goto LABEL_79;
      }
      if ( __dst.type != 1 )
        goto LABEL_78;
      if ( !inet_ntop(2, __dst.rdata, v134, 0x401u) )
        goto LABEL_45;
      v34 = 1;
      if ( *(_QWORD *)v134 != 0x302E302E302E30LL )
      {
        v120 = 0;
        goto LABEL_163;
      }
      goto LABEL_46;
    }
    if ( __dst.type <= 0x1Bu )
      break;
    if ( __dst.type != 28 )
    {
      if ( __dst.type == 33 )
      {
        v36 = 6;
        goto LABEL_76;
      }
      if ( __dst.type != 65 )
        goto LABEL_78;
      if ( v14 )
      {
        v37 = objc_retainAutoreleasedReturnValue(
                +[DLWDNSHTTPSRecord responseWithRData:length:](
                  &OBJC_CLASS___DLWDNSHTTPSRecord,
                  "responseWithRData:length:",
                  __dst.rdata,
                  __dst.rdlength));
        v38 = v37;
        if ( v37 )
        {
          objc_msgSend(v37, "setTtl:", ttl);
          v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "ipv4Hints"));
          v40 = objc_msgSend(v39, "count");
          objc_release(v39);
          if ( v40 )
          {
            v41 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "ipv4Hints"));
            v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v41, "firstObject"));
            v43 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
            -[DLWDNSResult setIp4:](v43, "setIp4:", v42);
            objc_release(v43);
            objc_release(v42);
            objc_release(v41);
          }
          v44 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "ipv6Hints"));
          v45 = objc_msgSend(v44, "count");
          objc_release(v44);
          if ( v45 )
          {
            v46 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "ipv6Hints"));
            v47 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "firstObject"));
            v48 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
            -[DLWDNSResult setIp6:](v48, "setIp6:", v47);
            objc_release(v48);
            objc_release(v47);
            objc_release(v46);
          }
          v49 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "ech"));
          v50 = objc_msgSend(v49, "length");
          objc_release(v49);
          if ( v50 )
          {
            v51 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "ech"));
            v52 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
            -[DLWDNSResult setEch:](v52, "setEch:", v51);
            objc_release(v52);
            objc_release(v51);
          }
          v53 = CFAbsoluteTimeGetCurrent() + (double)ttl;
          v54 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
          -[DLWDNSResult setExpire:](v54, "setExpire:", v53);
          objc_release(v54);
          v55 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
          v56 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
          v57 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery hostKey](v14, "hostKey"));
          v58 = v57;
          v59 = v57 ? v57 : v128;
          -[DLWDNSContext saveDNSResult:forDomain:](v55, "saveDNSResult:forDomain:", v56, v59);
          objc_release(v58);
          objc_release(v56);
          objc_release(v55);
          if ( (v126 & 1) != 0 )
          {
            v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v38, "logDescription"));
            objc_release(v38);
            LODWORD(rdata) = 0;
            v120 = 0;
            v34 = 65;
            if ( v21 )
              goto LABEL_80;
            goto LABEL_79;
          }
        }
        objc_release(v38);
      }
      LODWORD(rdata) = 0;
      v120 = 0;
      v34 = 65;
      goto LABEL_79;
    }
    if ( !inet_ntop(30, __dst.rdata, v134, 0x401u) )
    {
LABEL_45:
      bzero(v134, 0x401u);
      goto LABEL_46;
    }
    if ( *(unsigned __int16 *)v134 ^ 0x3A3A | (unsigned __int8)v134[2] )
    {
      v120 = (*(_QWORD *)rdata ^ 0x120LL | *((unsigned __int16 *)rdata + 4)) == 0;
      v34 = 28;
LABEL_163:
      LODWORD(rdata) = 1;
      goto LABEL_79;
    }
    v34 = 28;
LABEL_46:
    if ( v31 == ++v33 )
      goto LABEL_78;
  }
  if ( __dst.type == 15 )
  {
    v36 = 2;
    goto LABEL_76;
  }
  if ( __dst.type != 16 )
    goto LABEL_78;
  if ( __dst.rdata )
  {
    __snprintf_chk(v134, (unsigned __int8)*__dst.rdata + 1LL, 0, 0x401u, "%s", (const char *)__dst.rdata + 1);
    LODWORD(rdata) = 0;
  }
  v120 = 0;
  v34 = 16;
LABEL_79:
  v21 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v134));
LABEL_80:
  if ( !v13 )
    goto LABEL_99;
  v60 = objc_retainAutoreleasedReturnValue(-[DLWLogger header](v13, "header"));
  v61 = (unsigned __int64)v60;
  if ( !v60 )
  {
LABEL_100:
    if ( v14 )
      goto LABEL_109;
    goto LABEL_135;
  }
  v121 = (int)rdata;
  if ( v31 )
  {
    objc_release(v60);
    goto LABEL_86;
  }
  v62 = (unsigned int)-[DLWLogger count](v13, "count");
  -[DLWLogger setCount:](v13, "setCount:", (unsigned int)(v62 - 1));
  objc_release((id)v61);
  v63 = v62 <= 1;
  LODWORD(rdata) = v121;
  if ( !v63 )
  {
LABEL_99:
    v61 = 0;
    goto LABEL_100;
  }
LABEL_86:
  v116 = (unsigned int)-[DLWLogger elapsed](v13, "elapsed");
  if ( byte_100804E10 == 1 )
  {
    v64 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    LODWORD(rdata) = v121;
    -[DLWLogger log:format:](
      v64,
      "log:format:",
      3,
      CFSTR("utun response query id => %@ id => %hu qid => %hu"),
      v128,
      -[DLWLogger queryId](v13, "queryId"),
      -[DLWLogger otherId](v13, "otherId"));
    objc_release(v64);
  }
  if ( v34 == 1 )
    v65 = (int)rdata;
  else
    v65 = 0;
  if ( (v65 & v124) != 1 || !(unsigned int)-[DLWLogger isAllowedPrivateIp](v21, "isAllowedPrivateIp") )
    goto LABEL_181;
  v66 = (unsigned __int8)-[__CFString isLocalFQDN](v128, "isLocalFQDN");
  if ( byte_100804E10 == 1 )
  {
    v67 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v67, "log:format:", 3, CFSTR("utun response reserved ip => %@, %@"), v128, v21);
    objc_release(v67);
  }
  if ( (v66 & 1) == 0 )
  {
    if ( byte_100804E10 == 1 )
    {
      v71 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v71,
        "log:format:",
        3,
        CFSTR("add \"private-ip-answer=true\" to [General] section or add \"%@\" to always-real-ip"),
        v128);
      objc_release(v71);
    }
    v113 = v9;
    rdata = (u_char *)objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dummyIpRecordForName:type:](v127, "dummyIpRecordForName:type:", v128, type));
    if ( byte_100804E10 == 1 )
    {
      v72 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v72, "log:format:", 3, CFSTR("utun response dummy ip => %@,%@"), v128, rdata);
      objc_release(v72);
    }
    v122 = objc_retainAutoreleasedReturnValue(-[DLWLogger payload](v13, "payload"));
    v73 = objc_retainAutoreleasedReturnValue(
            -[DLWDNSTunnel recordWithData:ip:ttl:queryId:](
              v127,
              "recordWithData:ip:ttl:queryId:",
              v122,
              rdata,
              1,
              -[DLWLogger otherId](v13, "otherId")));
    v74 = objc_retainAutoreleasedReturnValue(-[DLWLogger header](v13, "header"));
    -[DLWDNSTunnel writePacket:answer:](v127, "writePacket:answer:", v74, v73);
    objc_release(v74);
    objc_release(v73);
    objc_release(v122);
    v121 = 0;
    v9 = v113;
  }
  else
  {
LABEL_181:
    if ( ((unsigned int)-[DLWLogger resolve](v13, "resolve") & 1) != 0
      || (v68 = (unsigned int)-[DLWLogger queryId](v13, "queryId"),
          v68 == (unsigned int)-[DLWLogger otherId](v13, "otherId")) )
    {
      rdata = objc_retainAutoreleasedReturnValue(-[DLWLogger header](v13, "header"));
      -[DLWDNSTunnel writePacket:answer:](v127, "writePacket:answer:", rdata, v8);
    }
    else
    {
      v69 = __rev16((unsigned int)-[DLWLogger otherId](v13, "otherId"));
      rdata = (u_char *)objc_msgSend(v8, "mutableCopy");
      *(_WORD *)-[u_char mutableBytes](objc_retainAutorelease(rdata), "mutableBytes") = v69;
      v70 = objc_retainAutoreleasedReturnValue(-[DLWLogger header](v13, "header"));
      -[DLWDNSTunnel writePacket:answer:](v127, "writePacket:answer:", v70, rdata);
      objc_release(v70);
    }
  }
  objc_release(rdata);
  -[DLWLogger stop](v13, "stop");
  v61 = v116;
  LODWORD(rdata) = v121;
  if ( !v14 )
    goto LABEL_135;
LABEL_109:
  if ( v34 == 1 )
    goto LABEL_112;
  if ( v34 == 65 )
  {
    v123 = (int)rdata;
    v114 = v9;
    v118 = -[DLWDNSQuery elapsed](v14, "elapsed");
    if ( !-[DLWDNSQuery preferIPv6](v14, "preferIPv6")
      || (v85 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult")),
          v86 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip6](v85, "ip6")),
          objc_release(v86),
          objc_release(v85),
          !v86) )
    {
      v87 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
      v88 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip4](v87, "ip4"));
      objc_release(v88);
      objc_release(v87);
      v89 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
      v90 = v89;
      if ( v88 )
      {
        v91 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip4](v89, "ip4"));
        v92 = 1;
        goto LABEL_155;
      }
      v102 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip6](v89, "ip6"));
      objc_release(v102);
      objc_release(v90);
      if ( !v102 )
        goto LABEL_157;
    }
    v90 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
    v91 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ip6](v90, "ip6"));
    v92 = 28;
LABEL_155:
    objc_release(v90);
    if ( v91 )
    {
      -[DLWDNSQuery processWithIp:type:state:](v14, "processWithIp:type:state:", v91, v92, 1);
      objc_release(v91);
      goto LABEL_160;
    }
LABEL_157:
    if ( -[DLWDNSQuery echOnly](v14, "echOnly") )
    {
      v103 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](v14, "dnsResult"));
      v104 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult ech](v103, "ech"));
      v105 = -[NSData length](v104, "length");
      objc_release(v104);
      objc_release(v103);
      if ( v105 )
      {
        v125 = 65;
        -[DLWDNSQuery processWithIp:type:state:](v14, "processWithIp:type:state:", 0, 65, 1);
LABEL_161:
        v9 = v114;
        v61 = v118;
        LODWORD(rdata) = v123;
        goto LABEL_136;
      }
    }
LABEL_160:
    v125 = 65;
    goto LABEL_161;
  }
  if ( v34 != 28 )
    goto LABEL_135;
LABEL_112:
  v61 = -[DLWDNSQuery elapsed](v14, "elapsed");
  if ( !v31 )
  {
    v82 = v34;
    v83 = v14;
    v81 = 0;
    v84 = 8;
    goto LABEL_134;
  }
  if ( v34 != 28 || v120 || -[DLWDNSQuery supportsIPv6](v14, "supportsIPv6") )
  {
    if ( v124
      && (unsigned int)-[DLWLogger isAllowedPrivateIp](v21, "isAllowedPrivateIp")
      && ((unsigned int)-[__CFString isLocalFQDN](v128, "isLocalFQDN") & 1) == 0 )
    {
      v119 = v61;
      v115 = v9;
      if ( byte_100804E10 == 1 )
      {
        v106 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v106, "log:format:", 3, CFSTR("dns response reserved ip => %@, %@"), v128, v21);
        objc_release(v106);
      }
      v107 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v108 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager ruleOfFinal](v107, "ruleOfFinal"));
      objc_release(v107);
      objc_msgSend(v108, "maybeVpnWithHost:", v128);
      if ( (unsigned int)objc_msgSend(v108, "isVpn") )
      {
        -[DLWDNSQuery processWithIp:type:state:](v14, "processWithIp:type:state:", 0, v34, 2);
        LODWORD(rdata) = 0;
        v61 = v119;
      }
      else
      {
        v61 = v119;
        if ( ((unsigned int)-[DLWLogger mdns](v13, "mdns") & 1) == 0
          && (((unsigned int)rdata ^ 1) & 1) == 0
          && -[DLWLogger length](v21, "length") )
        {
          v109 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
          v110 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery hostKey](v14, "hostKey"));
          rdata = (u_char *)v110;
          if ( v110 )
            v111 = (__CFString *)v110;
          else
            v111 = v128;
          -[DLWDNSContext saveIp:domain:type:ttl:](v109, "saveIp:domain:type:ttl:", v21, v111, v34, ttl);
          objc_release(rdata);
          v112 = v109;
          v61 = v119;
          objc_release(v112);
          LODWORD(rdata) = 0;
        }
        -[DLWDNSQuery processWithIp:type:state:](v14, "processWithIp:type:state:", v21, v34, 4);
      }
      objc_release(v108);
      v125 = v34;
      v9 = v115;
    }
    else
    {
      if ( ((unsigned int)-[DLWLogger mdns](v13, "mdns") & 1) == 0
        && (((unsigned int)rdata ^ 1) & 1) == 0
        && -[DLWLogger length](v21, "length") )
      {
        v117 = v61;
        v75 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
        v76 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery hostKey](v14, "hostKey"));
        rdata = v9;
        v77 = v76;
        if ( v76 )
          v78 = (__CFString *)v76;
        else
          v78 = v128;
        -[DLWDNSContext saveIp:domain:type:ttl:](v75, "saveIp:domain:type:ttl:", v21, v78, v34, ttl);
        v79 = v77;
        v9 = rdata;
        objc_release(v79);
        v80 = v75;
        v61 = v117;
        objc_release(v80);
        LODWORD(rdata) = 0;
      }
      if ( -[DLWLogger length](v21, "length") )
        v81 = v21;
      else
        v81 = 0;
      v82 = v34;
      v83 = v14;
      v84 = 1;
LABEL_134:
      objc_msgSend(v83, "processWithIp:type:state:", v81, v82, v84);
LABEL_135:
      v125 = v34;
    }
  }
  else
  {
    v125 = 28;
    -[DLWDNSQuery processWithIp:type:state:](v14, "processWithIp:type:state:", 0, 28, 8);
    LODWORD(rdata) = 0;
  }
LABEL_136:
  if ( ((unsigned int)-[DLWLogger mdns](v13, "mdns") & 1) == 0
    && (_DWORD)rdata
    && v31
    && -[DLWLogger length](v21, "length") )
  {
    v93 = v61;
    v94 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
    v95 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery hostKey](v14, "hostKey"));
    v96 = v9;
    v97 = v95;
    if ( v95 )
      v98 = (__CFString *)v95;
    else
      v98 = v128;
    -[DLWDNSContext saveIp:domain:type:ttl:](v94, "saveIp:domain:type:ttl:", v21, v98, v34, ttl);
    v99 = v97;
    v9 = v96;
    objc_release(v99);
    v100 = v94;
    v61 = v93;
    objc_release(v100);
  }
  if ( (((unsigned int)-[DLWLogger mdns](v13, "mdns") ^ 1) & v126) == 1 )
  {
    v101 = v34;
    v22 = v128;
    if ( v101 == type && -[__CFString length](v128, "length") )
      -[DLWDNSTunnel logWithName:result:rtype:elapsed:server:](
        v127,
        "logWithName:result:rtype:elapsed:server:",
        v128,
        v21,
        v125,
        v61,
        v9);
  }
  else
  {
    v22 = v128;
  }
LABEL_149:
  objc_release(v21);
LABEL_150:
  objc_release(v14);
  objc_release(v13);
LABEL_151:
  objc_release(v22);
  objc_release(v9);
  objc_release(v8);
}