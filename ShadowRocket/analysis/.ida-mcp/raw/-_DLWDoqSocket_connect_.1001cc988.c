// -[DLWDoqSocket connect] @ 0x1001cc988 size=0x2e4
void __cdecl -[DLWDoqSocket connect](DLWDoqSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x20
  unsigned int v4; // w21
  DLWDNSServer *v5; // x21
  NSString *v6; // x22
  void *v7; // x20
  DLWDNSServer *v8; // x21
  void *v9; // x23
  __int64 v10; // x22
  NSData *v11; // x21
  DLWRuleManager *v12; // x25
  id v13; // x24
  DLWLogger *v14; // x25
  id v15; // x26
  id v16; // x25
  DLWSocketAddress *v17; // x25
  DLWLogger *v18; // x26
  id v19; // x27

  -[DLWDNSBaseSocket setPending:](self, "setPending:", 1);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v4 = -[DLWDNSServer hasNewProxy](v3, "hasNewProxy");
  objc_release(v3);
  if ( v4 )
  {
    -[DLWDoqSocket connectRelay](self, "connectRelay");
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v5, "host"));
    v7 = -[NSString copy](v6, "copy");
    objc_release(v6);
    objc_release(v5);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v9 = (void *)-[DLWDNSServer port](v8, "port");
    objc_release(v8);
    v10 = (unsigned int)(self->stateIndex + 1);
    self->stateIndex = v10;
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket remoteAddress](self, "remoteAddress"));
    if ( v11 )
    {
      -[DLWDoqSocket lookup:socketFD:address:](
        self,
        "lookup:socketFD:address:",
        v10,
        +[DLWUdpSocket createSocketWithAddress:](&OBJC_CLASS___DLWUdpSocket, "createSocketWithAddress:", v11),
        v11);
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager resolvePtrWithDomain:](v12, "resolvePtrWithDomain:", v7));
      objc_release(v12);
      if ( v13 )
      {
        if ( byte_100804E10 == 1 )
        {
          v14 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v15 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
          -[DLWLogger log:format:](
            v14,
            "log:format:",
            3,
            CFSTR("dns over quic <%@> config resolve host => %@ ptr => %@"),
            v15,
            v7,
            v13);
          objc_release(v15);
          objc_release(v14);
        }
        v16 = objc_retain(v13);
        objc_release(v7);
        v7 = v16;
      }
      v17 = objc_retainAutoreleasedReturnValue(+[DLWSocketAddress addressWithHost:port:](&OBJC_CLASS___DLWSocketAddress, "addressWithHost:port:", v7, v9));
      if ( v17 )
      {
        -[DLWDoqSocket lookup:socketFD:address:](
          self,
          "lookup:socketFD:address:",
          v10,
          +[DLWUdpSocket createSocketWithAddress:](&OBJC_CLASS___DLWUdpSocket, "createSocketWithAddress:", v17),
          v17);
      }
      else
      {
        if ( byte_100804E10 == 1 )
        {
          v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v19 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
          -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns over quic <%@> resolve host => %@"), v19, v7);
          objc_release(v19);
          objc_release(v18);
        }
        -[DLWDoqSocket lookupHost:port:stateIndex:](self, "lookupHost:port:stateIndex:", v7, v9, v10);
      }
      objc_release(v17);
      objc_release(v13);
    }
    objc_release(v11);
    objc_release(v7);
  }
}