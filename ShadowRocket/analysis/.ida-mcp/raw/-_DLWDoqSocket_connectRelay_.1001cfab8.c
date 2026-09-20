// -[DLWDoqSocket connectRelay] @ 0x1001cfab8 size=0x31c
void __cdecl -[DLWDoqSocket connectRelay](DLWDoqSocket *self, SEL a2)
{
  DLWDNSServer *v3; // x21
  DLWDNSRulePolicy *v4; // x22
  DLWServer *v5; // x19
  DLWLogger *v6; // x22
  id v7; // x23
  DLWDNSRulePolicy *v8; // x24
  NSString *v9; // x25
  id v10; // x26
  DLWDNSServer *v11; // x27
  DLWDNSRulePolicy *v12; // x28
  id v13; // x21
  DLWDNSServer *v14; // x22
  id v15; // x23
  OS_dispatch_queue *v16; // x24
  DLWRelaySocket *v17; // x21
  DLWRelaySocket *v18; // x21
  DLWRelaySocket *v19; // x21
  DLWRelaySocket *v20; // x21
  DLWDNSServer *v21; // x22
  NSString *v22; // x23
  DLWDNSServer *v23; // x20
  DLWDNSServer *v24; // [xsp+28h] [xbp-58h]

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v3, "policy"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy server](v4, "server"));
  objc_release(v4);
  objc_release(v3);
  if ( v5 )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket server](self, "server"));
      v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v24, "policy"));
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy name](v8, "name"));
      v10 = objc_retainAutoreleasedReturnValue(-[DLWServer localizedDescription](v5, "localizedDescription"));
      v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer policy](v11, "policy"));
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSRulePolicy group](v12, "group"));
      -[DLWLogger log:format:](
        v6,
        "log:format:",
        3,
        CFSTR("dns over proxy <%@> policy => %@ server => %@ group => %@"),
        v7,
        v9,
        v10,
        v13);
      objc_release(v13);
      objc_release(v12);
      objc_release(v11);
      objc_release(v10);
      objc_release(v9);
      objc_release(v8);
      objc_release(v24);
      objc_release(v7);
      objc_release(v6);
    }
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v14, "uuid"));
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
    v17 = objc_retainAutoreleasedReturnValue(
            +[DLWRelaySocket socketWithServer:socketId:delegate:queue:](
              &OBJC_CLASS___DLWRelaySocket,
              "socketWithServer:socketId:delegate:queue:",
              v5,
              v15,
              self,
              v16));
    -[DLWDoqSocket setRelay:](self, "setRelay:", v17);
    objc_release(v17);
    objc_release(v16);
    objc_release(v15);
    objc_release(v14);
    v18 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
    -[DLWRelaySocket setDnsRelay:](v18, "setDnsRelay:", 1);
    objc_release(v18);
    v19 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
    -[DLWRelaySocket checkActiveWithTimeout:](v19, "checkActiveWithTimeout:", 60.0);
    objc_release(v19);
    v20 = objc_retainAutoreleasedReturnValue(-[DLWDoqSocket relay](self, "relay"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer host](v21, "host"));
    v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
    -[DLWRelaySocket connectToHost:port:](v20, "connectToHost:port:", v22, -[DLWDNSServer port](v23, "port"));
    objc_release(v23);
    objc_release(v22);
    objc_release(v21);
    objc_release(v20);
  }
  else
  {
    -[DLWDoqSocket closeWithReason:](self, "closeWithReason:", CFSTR("proxy unavailable"));
  }
  objc_release(v5);
}