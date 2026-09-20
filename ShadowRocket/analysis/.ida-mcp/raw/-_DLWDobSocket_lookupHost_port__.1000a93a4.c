// -[DLWDobSocket lookupHost:port:] @ 0x1000a93a4 size=0x274
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWDobSocket lookupHost:port:](DLWDobSocket *self, SEL a2, id a3, unsigned __int16 a4)
{
  __int64 v4; // x22
  id v6; // x19
  DLWDNSServer *v7; // x21
  unsigned int v8; // w23
  DLWRuleManager *v9; // x23
  id v10; // x21
  DLWLogger *v11; // x23
  id v12; // x24
  id v13; // x23
  DLWSocketAddress *v14; // x23
  DLWChainSocket *v15; // x24
  id v16; // x22
  void *v17; // x24
  DLWLogger *v18; // x24
  id v19; // x25
  id v20; // [xsp+18h] [xbp-48h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  -[DLWDNSBaseSocket setPending:](self, "setPending:", 1);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v8 = -[DLWDNSServer hasNewProxy](v7, "hasNewProxy");
  objc_release(v7);
  if ( v8 )
  {
    -[DLWDobSocket lookupProxyHost:port:](self, "lookupProxyHost:port:", v6, v4);
  }
  else
  {
    v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v9, "resolvePtrWithDomain:", v6));
    objc_release(v9);
    if ( v10 )
    {
      if ( byte_100804E10 == 1 )
      {
        v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
        -[DLWLogger log:format:](
          v11,
          "log:format:",
          3,
          CFSTR("dns over proxy <%@> config resolve host => %@ ptr => %@"),
          v12,
          v6,
          v10);
        objc_release(v12);
        objc_release(v11);
      }
      v13 = objc_retain(v10);
      objc_release(v6);
      v6 = v13;
    }
    v14 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v6, v4));
    if ( v14 )
    {
      v15 = objc_retainAutoreleasedReturnValue(-[DLWDobSocket socket](self, "socket"));
      v20 = 0;
      -[DLWChainSocket connectToAddress:withTimeout:error:](v15, "connectToAddress:withTimeout:error:", v14, &v20, 5.0);
      v16 = objc_retain(v20);
      objc_release(v15);
      if ( v16 )
      {
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "localizedDescription"));
        -[DLWDobSocket closeWithReason:](self, "closeWithReason:", v17);
        objc_release(v17);
        objc_release(v16);
      }
    }
    else
    {
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket server](self, "server"));
        -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns over tcp <%@> resolve host => %@"), v19, v6);
        objc_release(v19);
        objc_release(v18);
      }
      -[DLWDobSocket lookupHost:port:options:](self, "lookupHost:port:options:", v6, v4, 128);
    }
    objc_release(v14);
    objc_release(v10);
  }
  objc_release(v6);
}