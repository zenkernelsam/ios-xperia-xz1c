// -[DLWDNSTunnel DNSQueryDidStart:] @ 0x1000e413c size=0x1c8
void __cdecl -[DLWDNSTunnel DNSQueryDidStart:](DLWDNSTunnel *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  void *v6; // x22
  NSMutableDictionary *v7; // x23
  DLWDNSQueryScheduler *v8; // x21
  NSMutableDictionary *v9; // x21
  void *v10; // x22
  void *v11; // x21
  NSMutableDictionary *v12; // x23
  void *v13; // x22
  NSMutableDictionary *v14; // x20

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_msgSend(v4, "queryId");
    v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
    -[DLWLogger log:format:](
      v5,
      "log:format:",
      3,
      CFSTR("dns query <%u> did start => %@ total => %ld"),
      v6,
      v4,
      -[NSMutableDictionary count](v7, "count"));
    objc_release(v7);
    objc_release(v5);
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queryScheduler](self, "queryScheduler"));
  -[DLWDNSQueryScheduler addQuery:](v8, "addQuery:", v4);
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
  v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "key"));
  -[NSMutableDictionary setObject:forKeyedSubscript:](v9, "setObject:forKeyedSubscript:", v4, v10);
  objc_release(v10);
  objc_release(v9);
  if ( (unsigned int)objc_msgSend(v4, "resolve") )
  {
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "hostKey"));
    v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
    v13 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v12, "objectForKeyedSubscript:", v11));
    objc_release(v12);
    if ( v13 )
    {
      objc_msgSend(v13, "transferQuery:", v4);
    }
    else
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
      -[NSMutableDictionary setObject:forKeyedSubscript:](v14, "setObject:forKeyedSubscript:", v4, v11);
      objc_release(v14);
    }
    objc_release(v13);
    objc_release(v11);
  }
  objc_release(v4);
}