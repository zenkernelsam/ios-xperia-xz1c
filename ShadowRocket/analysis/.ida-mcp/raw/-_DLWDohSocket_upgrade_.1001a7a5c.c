// -[DLWDohSocket upgrade] @ 0x1001a7a5c size=0x3b4
bool __cdecl -[DLWDohSocket upgrade](DLWDohSocket *self, SEL a2)
{
  DLWDoqSocket *v3; // x21
  DLWDoqSocket *v4; // x19
  unsigned __int8 v5; // w20
  int v6; // w20
  DLWLogger *v7; // x20
  DLWDNSServer *v8; // x21
  NSString *v9; // x22
  DLWLogger *v10; // x20
  DLWDNSServer *v11; // x21
  NSString *v12; // x22
  DLWChainSocket *v13; // x21
  OS_dispatch_queue *v14; // x22
  OS_dispatch_queue *v15; // x23
  DLWChainSocket *v16; // x21
  DLWDoqSocket *v17; // x0
  DLWDoqSocket *v18; // x20
  DLWDoqSocket *v19; // x21
  unsigned __int8 v20; // w22
  DLWLogger *v21; // x20
  DLWDNSServer *v22; // x21
  NSString *v23; // x22
  DLWDoqSocket *v24; // x20

  -[DLWDNSBaseSocket setRxPackets:](self, "setRxPackets:", 0);
  -[DLWDNSBaseSocket setTxPackets:](self, "setTxPackets:", 0);
  if ( -[DLWDNSBaseSocket keepAlive](self, "keepAlive") && (self->flags & 0x2000) != 0 )
    -[DLWDohSocket setUpgraded:](self, "setUpgraded:", 0);
  if ( (self->flags & 0xD) == 8 )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
    if ( v3 )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
      v5 = -[DLWDoqSocket upgrade](v4, "upgrade");
      objc_release(v4);
    }
    else
    {
      v5 = 0;
    }
    objc_release(v3);
  }
  else
  {
    v6 = -[DLWDohSocket upgraded](self, "upgraded");
    -[DLWDohSocket setUpgraded:](self, "setUpgraded:", (unsigned int)(v6 + 1));
    if ( v6 < 4 )
    {
      if ( byte_100804E10 )
      {
        v10 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
        v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v11, "address"));
        -[DLWLogger log:format:](
          v10,
          "log:format:",
          3,
          CFSTR("dns over https <%@> upgraded => %d"),
          v12,
          -[DLWDohSocket upgraded](self, "upgraded"));
        objc_release(v12);
        objc_release(v11);
        objc_release(v10);
      }
      -[DLWDohSocket cleanup](self, "cleanup");
      self->flags &= 0xFFFFFF9F;
      -[DLWDNSBaseSocket setPending:](self, "setPending:", 0);
      v5 = 1;
      -[DLWDNSBaseSocket setConnected:](self, "setConnected:", 1);
      v13 = objc_alloc(&OBJC_CLASS___DLWChainSocket);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
      v16 = -[DLWChainSocket initWithDelegate:delegateQueue:socketQueue:](
              v13,
              "initWithDelegate:delegateQueue:socketQueue:",
              self,
              v14,
              v15);
      -[DLWDobSocket setSocket:](self, "setSocket:", v16);
      objc_release(v16);
      objc_release(v15);
      objc_release(v14);
      if ( (self->flags & 0x80) != 0 )
      {
        v17 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
        if ( v17 )
        {
          v18 = v17;
          v19 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
          v20 = -[DLWDoqSocket upgrade](v19, "upgrade");
          objc_release(v19);
          objc_release(v18);
          if ( (v20 & 1) == 0 )
          {
            if ( byte_100804E10 == 1 )
            {
              v21 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
              v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v22, "address"));
              -[DLWLogger log:format:](
                v21,
                "log:format:",
                3,
                CFSTR("dns over https <%@> http/3 upgraded => %d"),
                v23,
                -[DLWDohSocket upgraded](self, "upgraded"));
              objc_release(v23);
              objc_release(v22);
              objc_release(v21);
            }
            self->flags &= ~0x80u;
            v24 = objc_retainAutoreleasedReturnValue(-[DLWDohSocket quic](self, "quic"));
            -[DLWDoqSocket close](v24, "close");
            objc_release(v24);
            -[DLWDohSocket setQuic:](self, "setQuic:", 0);
          }
          return 1;
        }
      }
    }
    else
    {
      if ( byte_100804E10 )
      {
        v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket dnsServer](self, "dnsServer"));
        v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v8, "address"));
        -[DLWLogger log:format:](
          v7,
          "log:format:",
          3,
          CFSTR("dns over https <%@> upgrade failed => %d"),
          v9,
          -[DLWDohSocket upgraded](self, "upgraded"));
        objc_release(v9);
        objc_release(v8);
        objc_release(v7);
      }
      return 0;
    }
  }
  return v5;
}