// -[DLWDNSTunnel resolveECH:options:callbackQueue:block:] @ 0x1000e0334 size=0x390
void __cdecl -[DLWDNSTunnel resolveECH:options:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        id a5,
        id a6)
{
  char v8; // w23
  id v10; // x19
  id v11; // x20
  id v12; // x21
  DLWDNSContext *v13; // x24
  void *v14; // x25
  id v15; // x23
  void *v16; // x24
  unsigned __int8 v17; // w25
  DLWLogger *v18; // x24
  void *v19; // x25
  void *v20; // x26
  NSMutableDictionary *v21; // x24
  void *v22; // x25
  DLWDNSQuery *v23; // x24
  void *v24; // x25
  DLWDNSQuery *v25; // x24
  void *v26; // x25
  void *v27; // x25
  OS_dispatch_queue *v28; // x25
  void *v29; // x25

  v8 = a4;
  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  if ( objc_msgSend(v10, "mode") == (void *)3 )
  {
    if ( (v8 & 1) == 0 )
    {
      v13 = objc_retainAutoreleasedReturnValue(+[DLWDNSContext sharedInstance](&OBJC_CLASS___DLWDNSContext, "sharedInstance"));
      v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "cacheKey"));
      v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSContext resultForDomain:](v13, "resultForDomain:", v14));
      objc_release(v14);
      objc_release(v13);
      v16 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "ech"));
      if ( objc_msgSend(v16, "length") )
      {
        v17 = (unsigned __int8)objc_msgSend(v15, "isExpired");
        objc_release(v16);
        if ( (v17 & 1) == 0 )
        {
          if ( byte_100804E10 == 1 )
          {
            v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "lookupHost"));
            v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "resolver"));
            -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns query use cache ech for %@: %@"), v19, v20);
            objc_release(v20);
            objc_release(v19);
            objc_release(v18);
          }
          -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
            self,
            "invokeLookupBlock:onQueue:result:preferIPv6:state:",
            v12,
            v11,
            v15,
            -[DLWDNSTunnel preferIPv6](self, "preferIPv6"),
            4);
          goto LABEL_14;
        }
      }
      else
      {
        objc_release(v16);
      }
      objc_release(v15);
    }
    v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
    v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "cacheKey"));
    v15 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v21, "objectForKeyedSubscript:", v22));
    objc_release(v22);
    objc_release(v21);
    if ( v15 )
    {
      objc_msgSend(v15, "transferBlock:queue:", v12, v11);
    }
    else
    {
      v23 = objc_alloc(&OBJC_CLASS___DLWDNSQuery);
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "lookupHost"));
      v25 = -[DLWDNSQuery initWithDelegate:host:](v23, "initWithDelegate:host:", self, v24);
      objc_release(v24);
      -[DLWDNSQuery setSupportsHTTPS:](v25, "setSupportsHTTPS:", 1);
      -[DLWDNSQuery setEchOnly:](v25, "setEchOnly:", 1);
      v26 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "cacheKey"));
      -[DLWDNSQuery setCacheKey:](v25, "setCacheKey:", v26);
      objc_release(v26);
      v27 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "resolver"));
      -[DLWDNSQuery setMdns:](v25, "setMdns:", objc_msgSend(v27, "isEqualToString:", CFSTR("mdns")));
      objc_release(v27);
      -[DLWDNSQuery transferBlock:queue:](v25, "transferBlock:queue:", v12, v11);
      v28 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
      -[DLWDNSQuery startWithQueue:](v25, "startWithQueue:", v28);
      objc_release(v28);
      v29 = objc_retainAutoreleasedReturnValue(objc_msgSend(v10, "resolver"));
      -[DLWDNSTunnel sendDNSQuery:server:](self, "sendDNSQuery:server:", v25, v29);
      objc_release(v29);
      objc_release(v25);
    }
LABEL_14:
    objc_release(v15);
    goto LABEL_15;
  }
  -[DLWDNSTunnel invokeLookupBlock:onQueue:result:preferIPv6:state:](
    self,
    "invokeLookupBlock:onQueue:result:preferIPv6:state:",
    v12,
    v11,
    0,
    -[DLWDNSTunnel preferIPv6](self, "preferIPv6"),
    4);
LABEL_15:
  objc_release(v12);
  objc_release(v11);
  objc_release(v10);
}