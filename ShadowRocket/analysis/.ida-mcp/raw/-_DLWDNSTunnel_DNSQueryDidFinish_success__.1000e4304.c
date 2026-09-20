// -[DLWDNSTunnel DNSQueryDidFinish:success:] @ 0x1000e4304 size=0x304
void __cdecl -[DLWDNSTunnel DNSQueryDidFinish:success:](DLWDNSTunnel *self, SEL a2, id a3, bool a4)
{
  _BOOL4 v4; // w21
  id v6; // x19
  DLWLogger *v7; // x22
  void *v8; // x23
  const __CFString *v9; // x24
  NSMutableDictionary *v10; // x21
  DLWDNSQueryScheduler *v11; // x21
  void *v12; // x21
  void *v13; // x0
  void *v14; // x22
  __int64 v15; // x25
  void *i; // x26
  __int64 v17; // x23
  NSMutableDictionary *v18; // x24
  void *v19; // x23
  void *v20; // x21
  NSMutableDictionary *v21; // x22
  void *v22; // x22
  NSMutableDictionary *v23; // x24
  id v24; // x23
  NSMutableDictionary *v25; // x20
  __int128 v26; // [xsp+20h] [xbp-120h] BYREF
  __int128 v27; // [xsp+30h] [xbp-110h]
  __int128 v28; // [xsp+40h] [xbp-100h]
  __int128 v29; // [xsp+50h] [xbp-F0h]
  _BYTE v30[128]; // [xsp+68h] [xbp-D8h] BYREF

  v4 = a4;
  v6 = objc_retain(a3);
  if ( v6 )
  {
    if ( byte_100804E10 == 1 )
    {
      v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v8 = objc_msgSend(v6, "queryId");
      if ( v4 )
        v9 = CFSTR("success");
      else
        v9 = CFSTR("fail");
      v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
      -[DLWLogger log:format:](
        v7,
        "log:format:",
        3,
        CFSTR("dns query <%u> did finish %@ => %@ total => %ld"),
        v8,
        v6,
        v9,
        -[NSMutableDictionary count](v10, "count"));
      objc_release(v10);
      objc_release(v7);
    }
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queryScheduler](self, "queryScheduler"));
    -[DLWDNSQueryScheduler removeQuery:](v11, "removeQuery:", v6);
    objc_release(v11);
    v28 = 0u;
    v29 = 0u;
    v26 = 0u;
    v27 = 0u;
    v12 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "socketIds"));
    v13 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
    if ( v13 )
    {
      v14 = v13;
      v15 = *(_QWORD *)v27;
      do
      {
        for ( i = 0; i != v14; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v27 != v15 )
            objc_enumerationMutation(v12);
          v17 = *(_QWORD *)(*((_QWORD *)&v26 + 1) + 8LL * (_QWORD)i);
          v18 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
          v19 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v18, "objectForKeyedSubscript:", v17));
          objc_release(v18);
          objc_msgSend(v19, "finishQueryId:otherId:", objc_msgSend(v6, "queryId"), objc_msgSend(v6, "upstreamOtherId"));
          objc_release(v19);
        }
        v14 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v26, v30, 16);
      }
      while ( v14 );
    }
    objc_release(v12);
    v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "key"));
    if ( v20 )
    {
      v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
      -[NSMutableDictionary removeObjectForKey:](v21, "removeObjectForKey:", v20);
      objc_release(v21);
    }
    if ( (unsigned int)objc_msgSend(v6, "resolve") )
    {
      v22 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "hostKey"));
      v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
      v24 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v23, "objectForKeyedSubscript:", v22));
      objc_release(v23);
      if ( v24 == v6 )
      {
        v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queries](self, "queries"));
        -[NSMutableDictionary removeObjectForKey:](v25, "removeObjectForKey:", v22);
        objc_release(v25);
      }
      objc_release(v24);
      objc_release(v22);
    }
    objc_release(v20);
  }
  objc_release(v6);
}