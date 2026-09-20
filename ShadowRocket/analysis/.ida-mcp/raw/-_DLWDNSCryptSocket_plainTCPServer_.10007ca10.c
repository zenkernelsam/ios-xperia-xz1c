// -[DLWDNSCryptSocket plainTCPServer] @ 0x10007ca10 size=0x2c8
id __cdecl -[DLWDNSCryptSocket plainTCPServer](DLWDNSCryptSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x20
  DLWDNSServer *v4; // x19
  DLWDNSServer *v5; // x21
  DLWDNSServer *v6; // x22
  NSString *v7; // x23
  NSString *v8; // x20
  DLWDNSServer *v9; // x22
  NSString *v10; // x21
  DLWDNSServer *v11; // x23
  NSString *v12; // x24
  void *v13; // x22
  DLWDNSServer *v14; // x23
  NSString *v15; // x24
  NSString *v16; // x22
  NSString *v17; // x25
  DLWDNSServer *v18; // x22
  DLWDNSServer *v19; // x23
  DLWDNSServer *v20; // x23

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpServer](self, "tcpServer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpServer](self, "tcpServer"));
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    if ( -[DLWDNSServer isIPv6](v5, "isIPv6") )
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v6, "host"));
      v8 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("[%@]"), v7));
      objc_release(v7);
    }
    else
    {
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v6, "host"));
    }
    objc_release(v6);
    objc_release(v5);
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v10 = objc_retainAutoreleasedReturnValue(
            +[NSString stringWithFormat:](
              &OBJC_CLASS___NSString,
              "stringWithFormat:",
              CFSTR("tcp://%@:%u"),
              v8,
              -[DLWDNSServer port](v9, "port")));
    objc_release(v9);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v11, "address"));
    v13 = -[NSString rangeOfString:](v12, "rangeOfString:", CFSTR("#"));
    objc_release(v12);
    objc_release(v11);
    if ( v13 != (void *)0x7FFFFFFFFFFFFFFFLL )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v14, "address"));
      v16 = objc_retainAutoreleasedReturnValue(-[NSString substringFromIndex:](v15, "substringFromIndex:", v13));
      v17 = objc_retainAutoreleasedReturnValue(-[NSString stringByAppendingString:](v10, "stringByAppendingString:", v16));
      objc_release(v10);
      objc_release(v16);
      objc_release(v15);
      objc_release(v14);
      v10 = v17;
    }
    v18 = -[DLWDNSServer initWithAddress:](objc_alloc(&OBJC_CLASS___DLWDNSServer), "initWithAddress:", v10);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    -[DLWDNSServer setIsDirect:](v18, "setIsDirect:", -[DLWDNSServer isDirect](v19, "isDirect"));
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    -[DLWDNSServer setIsAssigned:](v18, "setIsAssigned:", -[DLWDNSServer isAssigned](v20, "isAssigned"));
    objc_release(v20);
    -[DLWDNSCryptSocket setTcpServer:](self, "setTcpServer:", v18);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSCryptSocket tcpServer](self, "tcpServer"));
    objc_release(v18);
    objc_release(v10);
    objc_release(v8);
  }
  return objc_autoreleaseReturnValue(v4);
}