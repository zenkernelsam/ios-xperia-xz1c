// -[DLWDNSTunnel dnsSocketDidClose:] @ 0x1000de0c4 size=0x3d0
void __cdecl -[DLWDNSTunnel dnsSocketDidClose:](DLWDNSTunnel *self, SEL a2, id a3)
{
  id v4; // x20
  DLWLogger *v5; // x0
  DLWLogger *v6; // x21
  void *v7; // x22
  unsigned int v8; // w22
  DLWSentinel *v9; // x21
  unsigned int v10; // w23
  __CFString *v11; // x0
  DLWLogger *v12; // x21
  NSMutableDictionary *v13; // x22
  void *v14; // x0
  void *v15; // x23
  unsigned __int8 v16; // w24
  __CFString *v17; // x22
  DLWLogger *v18; // x21
  void *v19; // x23
  DLWSentinel *v20; // x24
  NSMutableDictionary *v21; // x21
  id v22; // x23
  DLWLogger *v23; // x22
  void *v24; // x23
  unsigned int v25; // w0
  const __CFString *v26; // x22
  DLWLogger *v27; // x23
  NSMutableDictionary *v28; // x21
  void *v29; // x22

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = v5;
    if ( v4 )
    {
      v7 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
      -[DLWLogger log:format:](v6, "log:format:", 0, CFSTR("dns socket did closed => %@"), v7);
      objc_release(v7);
    }
    else
    {
      -[DLWLogger log:format:](v5, "log:format:", 0, CFSTR("dns socket did closed => %@"), CFSTR("unknown"));
    }
    objc_release(v6);
  }
  if ( v4 )
  {
    v8 = (unsigned int)objc_msgSend(v4, "sentinel");
    v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel sentinel](self, "sentinel"));
    v10 = -[DLWSentinel value](v9, "value");
    objc_release(v9);
    v11 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "socketId"));
    v12 = (DLWLogger *)v11;
    if ( v8 != v10 )
    {
      if ( !v11 )
        v11 = &stru_100735290;
      v17 = objc_retain(v11);
      objc_release(v12);
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        v19 = objc_msgSend(v4, "sentinel");
        v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel sentinel](self, "sentinel"));
        -[DLWLogger log:format:](
          v18,
          "log:format:",
          3,
          CFSTR("dns socket remove sentinel dismatch %@ %d != %d"),
          v17,
          v19,
          -[DLWSentinel value](v20, "value"));
        objc_release(v20);
        objc_release(v18);
      }
      v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
      v22 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v21, "objectForKeyedSubscript:", v17));
      objc_release(v22);
      objc_release(v21);
      if ( v22 == v4 )
        -[DLWDNSTunnel removeDnsSocketForKey:](self, "removeDnsSocketForKey:", v17);
      v12 = (DLWLogger *)v17;
      goto LABEL_32;
    }
    if ( v11 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
      v14 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", v12));
      if ( v14 )
      {
        v15 = v14;
        if ( ((unsigned int)objc_msgSend(v4, "keepAlive") & 1) == 0 )
        {
          objc_release(v15);
          objc_release(v13);
LABEL_26:
          v25 = (unsigned int)objc_msgSend(v4, "keepAlive");
          if ( byte_100804E10 == 1 )
          {
            if ( v25 )
              v26 = CFSTR("dns socket remove => %@ reason => failed to upgrade");
            else
              v26 = CFSTR("dns socket remove => %@ reason => temporary dns");
            v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](v27, "log:format:", 3, v26, v12);
            objc_release(v27);
          }
          -[DLWDNSTunnel removeDnsSocketForKey:](self, "removeDnsSocketForKey:", v12);
          goto LABEL_32;
        }
        v16 = (unsigned __int8)objc_msgSend(v4, "upgrade");
        objc_release(v15);
        objc_release(v13);
        if ( (v16 & 1) == 0 )
          goto LABEL_26;
      }
      else
      {
        objc_release(v13);
      }
    }
    if ( byte_100804E10 == 1 )
    {
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v24 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "server"));
      -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("dns socket did upgraded => %@"), v24);
      objc_release(v24);
      objc_release(v23);
    }
    goto LABEL_32;
  }
  if ( byte_100804E10 == 1 )
  {
    v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("dns socket was removed"));
LABEL_32:
    objc_release(v12);
  }
  if ( -[DLWDNSTunnel running](self, "running") )
  {
    v28 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
    v29 = -[NSMutableDictionary count](v28, "count");
    objc_release(v28);
    if ( !v29 )
      -[DLWDNSTunnel recreateAllSockets](self, "recreateAllSockets");
  }
  objc_release(v4);
}