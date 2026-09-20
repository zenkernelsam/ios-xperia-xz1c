// -[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:] @ 0x1000e2af0 size=0x484
void __cdecl -[DLWDNSTunnel queryWithHost:servers:cacheKey:options:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        id a4,
        id a5,
        unsigned __int64 a6,
        id a7,
        id a8)
{
  char v10; // w24
  id v13; // x23
  NSArray *v14; // x22
  id v15; // x21
  id v16; // x27
  id v17; // x20
  NSUInteger v18; // x0
  NSArray *v19; // x19
  DLWDNSQuery *v20; // x28
  id v21; // x19
  OS_dispatch_queue *v22; // x19
  NSUInteger v23; // x0
  DLWInterfaceManager *v24; // x19
  NSArray *v25; // x20
  NSArray *v26; // x19
  void *v27; // x0
  void *v28; // x28
  int v29; // w26
  __int64 v30; // x27
  __int64 v31; // x25
  DLWDNSTunnel *v32; // x24
  void *i; // x23
  void *v34; // x19
  NSMutableDictionary *v35; // x22
  void *v36; // x24
  void *v37; // x0
  void *v38; // x20
  id v39; // x0
  void *v40; // x21
  NSMutableDictionary *v41; // x22
  id v42; // x20
  const __CFString *v43; // x3
  id v44; // [xsp+0h] [xbp-170h]
  id v45; // [xsp+8h] [xbp-168h]
  NSArray *v46; // [xsp+10h] [xbp-160h]
  id v47; // [xsp+18h] [xbp-158h]
  id v48; // [xsp+20h] [xbp-150h]
  NSArray *obj; // [xsp+28h] [xbp-148h]
  DLWDNSQuery *v50; // [xsp+30h] [xbp-140h]
  __int128 v52; // [xsp+40h] [xbp-130h] BYREF
  __int128 v53; // [xsp+50h] [xbp-120h]
  __int128 v54; // [xsp+60h] [xbp-110h]
  __int128 v55; // [xsp+70h] [xbp-100h]
  _BYTE v56[128]; // [xsp+88h] [xbp-E8h] BYREF
  const __CFString *v57; // [xsp+108h] [xbp-68h] BYREF

  v10 = a6;
  v13 = objc_retain(a3);
  v14 = (NSArray *)objc_retain(a4);
  v15 = objc_retain(a5);
  v16 = objc_retain(a7);
  v17 = objc_retain(a8);
  v18 = -[NSArray count](v14, "count");
  if ( v10 < 0 && !v18 )
  {
    v57 = CFSTR("system");
    v19 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v57, 1));
    objc_release(v14);
    v14 = v19;
  }
  v20 = -[DLWDNSQuery initWithDelegate:host:](
          objc_alloc(&OBJC_CLASS___DLWDNSQuery),
          "initWithDelegate:host:",
          self,
          v13);
  -[DLWDNSQuery transferBlock:queue:](v20, "transferBlock:queue:", v17, v16);
  -[DLWDNSQuery setCacheKey:](v20, "setCacheKey:", v15);
  if ( (void *)-[NSArray count](v14, "count") == (void *)1 )
  {
    v21 = objc_retainAutoreleasedReturnValue(-[NSArray firstObject](v14, "firstObject"));
    -[DLWDNSQuery setMdns:](v20, "setMdns:", objc_msgSend(v21, "isEqualToString:", CFSTR("mdns")));
    objc_release(v21);
  }
  else
  {
    -[DLWDNSQuery setMdns:](v20, "setMdns:", 0);
  }
  v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
  -[DLWDNSQuery startWithQueue:](v20, "startWithQueue:", v22);
  objc_release(v22);
  if ( (v10 & 8) != 0 )
  {
    if ( !-[DLWDNSTunnel isIPv6Enabled](self, "isIPv6Enabled") )
    {
      -[DLWDNSQuery setSupportsIP4P:](v20, "setSupportsIP4P:", 1);
      if ( (v10 & 0x40) == 0 )
        goto LABEL_12;
      goto LABEL_11;
    }
    -[DLWDNSQuery setSupportsIPv6:](v20, "setSupportsIPv6:", 1);
  }
  if ( (v10 & 0x40) != 0 )
LABEL_11:
    -[DLWDNSQuery setSupportsHTTPS:](v20, "setSupportsHTTPS:", 1);
LABEL_12:
  v23 = -[NSArray count](v14, "count");
  if ( (v10 & 0x18) != 0 && !v23 )
  {
    v50 = v20;
    v48 = v17;
    v24 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
    v25 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager proxyDNSServers](v24, "proxyDNSServers"));
    objc_release(v24);
    v54 = 0u;
    v55 = 0u;
    v52 = 0u;
    v53 = 0u;
    v26 = objc_retain(v25);
    v27 = -[NSArray countByEnumeratingWithState:objects:count:](
            v26,
            "countByEnumeratingWithState:objects:count:",
            &v52,
            v56,
            16);
    obj = v26;
    if ( v27 )
    {
      v28 = v27;
      v44 = v16;
      v45 = v15;
      v46 = v14;
      v47 = v13;
      v29 = 0;
      v30 = *(_QWORD *)v53;
      v31 = v10 & 0x10;
      v32 = self;
      do
      {
        for ( i = 0; i != v28; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v53 != v30 )
            objc_enumerationMutation(obj);
          v34 = *(void **)(*((_QWORD *)&v52 + 1) + 8LL * (_QWORD)i);
          if ( !v31
            || ((unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v52 + 1) + 8LL * (_QWORD)i), "needsResolve") & 1) == 0 )
          {
            v35 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel alterServers](v32, "alterServers", v44, v45, v46, v47));
            v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v34, "address"));
            v37 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v35, "objectForKeyedSubscript:", v36));
            v38 = v37;
            if ( v37 )
              v39 = objc_retain(v37);
            else
              v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v34, "uuid"));
            v40 = v39;
            objc_release(v38);
            objc_release(v36);
            objc_release(v35);
            v32 = self;
            v41 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
            v42 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v41, "objectForKeyedSubscript:", v40));
            objc_release(v41);
            if ( !v42 )
              v42 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel createSocketWithServer:](self, "createSocketWithServer:", v34));
            ++v29;
            -[DLWDNSQuery writeTo:type:](v50, "writeTo:type:", v42, CFSTR("proxy"));
            objc_release(v42);
            objc_release(v40);
          }
        }
        v28 = -[NSArray countByEnumeratingWithState:objects:count:](
                obj,
                "countByEnumeratingWithState:objects:count:",
                &v52,
                v56,
                16);
      }
      while ( v28 );
      objc_release(obj);
      v14 = v46;
      v13 = v47;
      v16 = v44;
      v15 = v45;
      v20 = v50;
      if ( v29 )
        goto LABEL_39;
    }
    else
    {
      objc_release(v26);
      v31 = v10 & 0x10;
      v32 = self;
    }
    if ( v31 )
      v43 = CFSTR("system");
    else
      v43 = &stru_100735290;
    -[DLWDNSTunnel sendDNSQuery:server:](v32, "sendDNSQuery:server:", v20, v43, v44, v45, v46, v47);
LABEL_39:
    objc_release(obj);
    v17 = v48;
    goto LABEL_40;
  }
  -[DLWDNSTunnel sendDNSQuery:servers:](self, "sendDNSQuery:servers:", v20, v14);
LABEL_40:
  objc_release(v20);
  objc_release(v17);
  objc_release(v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v13);
}