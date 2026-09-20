// -[DLWDNSQuery processWithIp:type:state:] @ 0x1000a46d0
void __cdecl -[DLWDNSQuery processWithIp:type:state:](DLWDNSQuery *self, SEL a2, id a3, unsigned __int16 a4, int a5)
{
  DLWDNSResult *v5; // x24
  int v7; // w21
  id v9; // x19
  int v10; // w22
  DLWDNSResult *v11; // x0
  DLWDNSResult *v12; // x22
  DLWDNSResult *v13; // x19
  unsigned int v14; // w21
  DLWDNSResult *v15; // x21
  DLWLogger *v16; // x21
  __int64 v17; // x22
  NSString *v18; // x23
  int v19; // w0
  DLWDNSResult *v20; // x21
  __int64 v21; // x23
  NSString *v22; // x22
  DLWDNSResult *v23; // x22
  unsigned __int8 v24; // w23
  DLWDNSQueryDelegate *v25; // x0

  v7 = a4;
  v9 = objc_retain(a3);
  -[DLWDNSQuery setFlags:](self, "setFlags:", -[DLWDNSQuery flags](self, "flags") | a5);
  v10 = -[DLWDNSQuery count](self, "count");
  -[DLWDNSQuery setCount:](self, "setCount:", (unsigned int)(v10 - 1));
  if ( v9 || v10 <= 1 )
  {
    if ( !v9 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
      v14 = -[DLWDNSResult hasAny](v13, "hasAny");
      objc_release(v13);
      if ( v14 )
      {
        v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
        v9 = objc_retainAutoreleasedReturnValue(
               -[DLWDNSResult preferredIpWithIPv6:](
                 v15,
                 "preferredIpWithIPv6:",
                 -[DLWDNSQuery preferIPv6](self, "preferIPv6")));
        objc_release(v15);
        if ( byte_100804E10 == 1 )
        {
          v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v17 = -[DLWDNSQuery queryId](self, "queryId");
          v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
          -[DLWLogger log:format:](
            v16,
            "log:format:",
            3,
            CFSTR("dns query <%u> use last response => %@, %@"),
            v17,
            v18,
            v9);
          objc_release(v18);
          objc_release(v16);
        }
      }
      else
      {
        v9 = 0;
      }
      goto LABEL_19;
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
    v12 = v11;
    if ( v7 == 28 )
    {
      -[DLWDNSResult setIp6:](v11, "setIp6:", v9);
      objc_release(v12);
      if ( -[DLWDNSQuery count](self, "count") <= 0
        || -[DLWDNSQuery preferIPv6](self, "preferIPv6")
        || !-[DLWDNSQuery supportsIPv4](self, "supportsIPv4") )
      {
LABEL_19:
        v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
        v24 = -[DLWDNSResult hasAny](v23, "hasAny");
        if ( (v24 & 1) != 0 )
          goto LABEL_20;
        if ( !-[DLWDNSQuery echOnly](self, "echOnly") )
        {
          v20 = 0;
          goto LABEL_27;
        }
        v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
        if ( -[DLWDNSResult hasEch](v5, "hasEch") )
        {
LABEL_20:
          v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery dnsResult](self, "dnsResult"));
          if ( (v24 & 1) != 0 )
          {
LABEL_27:
            objc_release(v23);
            -[DLWDNSQuery drainCallbacksWithResult:state:](self, "drainCallbacksWithResult:state:", v20, 0);
            -[DLWDNSQuery endQueryTimeout](self, "endQueryTimeout");
            v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery delegate](self, "delegate"));
            v22 = (NSString *)v25;
            if ( v25 )
              -[DLWDNSQueryDelegate DNSQueryDidFinish:success:](v25, "DNSQueryDidFinish:success:", self, 1);
            goto LABEL_29;
          }
        }
        else
        {
          v20 = 0;
        }
        objc_release(v5);
        goto LABEL_27;
      }
    }
    else
    {
      -[DLWDNSResult setIp4:](v11, "setIp4:", v9);
      objc_release(v12);
      v19 = -[DLWDNSQuery count](self, "count");
      if ( v7 != 1 || v19 <= 0 || !-[DLWDNSQuery preferIPv6](self, "preferIPv6") )
        goto LABEL_19;
    }
    if ( byte_100804E10 != 1 )
      goto LABEL_30;
    v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v21 = -[DLWDNSQuery queryId](self, "queryId");
    v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery host](self, "host"));
    -[DLWDNSResult log:format:](
      v20,
      "log:format:",
      3,
      CFSTR("dns query <%u> defer for preferred type => %@, %@"),
      v21,
      v22,
      v9);
LABEL_29:
    objc_release(v22);
    objc_release(v20);
    goto LABEL_30;
  }
  v9 = 0;
LABEL_30:
  objc_release(v9);
}
