// -[DLWDNSQuery doQueryTimeout] @ 0x1000a3bc8
void __cdecl -[DLWDNSQuery doQueryTimeout](DLWDNSQuery *self, SEL a2)
{
  DLWDNSResult *v2; // x24
  DLWDNSResult *v4; // x21
  id v5; // x20
  NSData *v6; // x20
  NSData *v7; // x20
  void *v8; // x21
  NSData *v9; // x22
  res_9_ns_rr *v10; // x2
  DLWLogger *v11; // x21
  DLWDNSContext *v12; // x20
  DLWLogger *v13; // x22
  DLWLogger *v14; // x23
  DLWDNSContext *v15; // x20
  NSString *v16; // x22
  __int64 v17; // x20
  int *v18; // x0
  void *v19; // x25
  __int64 v20; // x20
  unsigned int v21; // w22
  DLWDNSResult *v22; // x0
  DLWDNSResult *v23; // x21
  DLWDNSResult *v24; // x21
  unsigned __int8 v25; // w23
  DLWDNSResult *v26; // x22
  DLWDNSQueryDelegate *v27; // x21
  DLWDNSQueryDelegate *v28; // x21
  res_9_ns_msg v29; // [xsp+20h] [xbp-4B0h] BYREF
  res_9_ns_rr v30; // [xsp+70h] [xbp-460h] BYREF

  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSResult preferredIpWithIPv6:](v4, "preferredIpWithIPv6:", -[DLWDNSQuery preferIPv6](self, "preferIPv6")));
  objc_release(v4);
  if ( !v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
    objc_release(v6);
    if ( !v6 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery hostKey](self, "hostKey"));
      v11 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:type:](v15, "resultForDomain:type:", v16, 255));
      objc_release(v16);
      objc_release(v15);
      if ( v11 )
      {
        v5 = objc_retainAutoreleasedReturnValue(
               -[DLWLogger preferredIpWithIPv6:](
                 v11,
                 "preferredIpWithIPv6:",
                 -[DLWDNSQuery preferIPv6](self, "preferIPv6")));
        if ( byte_100804E10 != 1 )
          goto LABEL_23;
        v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v2 = (DLWDNSResult *)-[DLWDNSQuery queryId](self, "queryId");
        v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
        -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("dns query <%u> cache => %@, %@"), v2, v14, v5);
        goto LABEL_21;
      }
      if ( byte_100804E10 != 1 )
      {
        v5 = 0;
LABEL_23:
        objc_release(v11);
        if ( v5 )
        {
          v21 = (unsigned int)objc_msgSend(v5, "containsString:", CFSTR(":"));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
          v23 = v22;
          if ( v21 )
            -[DLWDNSResult setIp6:](v22, "setIp6:", v5);
          else
            -[DLWDNSResult setIp4:](v22, "setIp4:", v5);
          objc_release(v23);
        }
        goto LABEL_28;
      }
      v13 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v20 = -[DLWDNSQuery queryId](self, "queryId");
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
      -[DLWLogger log:format:](v13, "log:format:", 3, CFSTR("dns query <%u> timeout => %@"), v20, v14);
      goto LABEL_20;
    }
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
    v8 = -[NSData bytes](objc_retainAutorelease(v7), "bytes");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
    LODWORD(v8) = sub_1000A2840(v8, -[NSData length](v9, "length"), &v29);
    objc_release(v9);
    objc_release(v7);
    if ( ((unsigned int)v8 & 0x80000000) == 0 )
    {
      res_9_ns_parserr(&v29, ns_s_qd, 0, &v30);
      if ( v30.name[0] )
        v10 = &v30;
      else
        v10 = (res_9_ns_rr *)".";
      v11 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v10));
      v12 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      v13 = (DLWLogger *)objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:type:](v12, "resultForDomain:type:", v11, v30.type));
      objc_release(v12);
      if ( v13 )
      {
        v5 = objc_retainAutoreleasedReturnValue(
               -[DLWLogger preferredIpWithIPv6:](
                 v13,
                 "preferredIpWithIPv6:",
                 -[DLWDNSQuery preferIPv6](self, "preferIPv6")));
        if ( byte_100804E10 != 1 )
        {
LABEL_22:
          objc_release(v13);
          goto LABEL_23;
        }
        v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v14,
          "log:format:",
          3,
          CFSTR("dns query <%u> cache => %@, %@"),
          -[DLWDNSQuery queryId](self, "queryId"),
          v11,
          v5);
LABEL_21:
        objc_release(v14);
        goto LABEL_22;
      }
      if ( byte_100804E10 != 1 )
      {
        v5 = 0;
        goto LABEL_22;
      }
      v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v14,
        "log:format:",
        3,
        CFSTR("dns query <%u> timeout => %@"),
        -[DLWDNSQuery queryId](self, "queryId"),
        v11);
LABEL_20:
      v5 = 0;
      goto LABEL_21;
    }
    if ( byte_100804E10 == 1 )
    {
      v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = -[DLWDNSQuery queryId](self, "queryId");
      v18 = __error();
      v2 = (DLWDNSResult *)strerror(*v18);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery payload](self, "payload"));
      v19 = objc_retainAutoreleasedReturnValue(-[DLWLogger base64EncodedStringWithOptions:](v14, "base64EncodedStringWithOptions:", 4));
      -[DLWLogger log:format:](
        v11,
        "log:format:",
        0,
        CFSTR("dns query <%u> ns_initparse error => %s host => %@ data => %@"),
        v17,
        v2,
        v13,
        v19);
      objc_release(v19);
      goto LABEL_20;
    }
    v5 = 0;
  }
LABEL_28:
  v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
  v25 = -[DLWDNSResult hasAny](v24, "hasAny");
  if ( (v25 & 1) == 0 )
  {
    if ( !-[DLWDNSQuery echOnly](self, "echOnly") )
    {
      v26 = 0;
      goto LABEL_36;
    }
    v2 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
    if ( !-[DLWDNSResult hasEch](v2, "hasEch") )
    {
      v26 = 0;
      goto LABEL_34;
    }
  }
  v26 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
  if ( (v25 & 1) == 0 )
LABEL_34:
    objc_release(v2);
LABEL_36:
  objc_release(v24);
  -[DLWDNSQuery drainCallbacksWithResult:state:](self, "drainCallbacksWithResult:state:", v26, 1);
  v27 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
  objc_release(v27);
  if ( v27 )
  {
    v28 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
    -[DLWDNSQueryDelegate DNSQueryDidFinish:success:](v28, "DNSQueryDidFinish:success:", self, v5 != 0);
    objc_release(v28);
  }
  objc_release(v26);
  objc_release(v5);
}
