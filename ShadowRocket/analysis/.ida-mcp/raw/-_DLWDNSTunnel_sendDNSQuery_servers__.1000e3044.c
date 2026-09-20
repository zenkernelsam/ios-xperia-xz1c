// -[DLWDNSTunnel sendDNSQuery:servers:] @ 0x1000e3044 size=0x69c
void __cdecl -[DLWDNSTunnel sendDNSQuery:servers:](DLWDNSTunnel *self, SEL a2, id a3, id a4)
{
  id v6; // x27
  id v7; // x19
  void *v8; // x20
  id v9; // x24
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x21
  void *i; // x19
  void *v14; // x25
  DLWDNSTunnel *v15; // x0
  id v16; // x2
  __int64 v17; // x3
  DLWLogger *v18; // x20
  void *v19; // x25
  NSMutableDictionary *v20; // x27
  void *v21; // x20
  NSMutableDictionary *v22; // x27
  id v23; // x28
  NSMutableSet *v24; // x27
  unsigned __int8 v25; // w26
  DLWDNSServer *v26; // x27
  NSMutableDictionary *v27; // x26
  id v28; // x24
  NSMutableSet *v29; // x24
  id v30; // x26
  unsigned __int8 v31; // w22
  NSMutableSet *v32; // x22
  void *v33; // x24
  DLWLogger *v34; // x22
  void *v35; // x24
  void *v36; // x26
  void *v37; // x27
  void *v38; // x0
  DLWLogger *v39; // x24
  void *v40; // x26
  DLWLogger *v41; // x22
  void *v42; // x24
  void *v43; // x26
  id v44; // [xsp+20h] [xbp-140h]
  id v45; // [xsp+28h] [xbp-138h]
  void *v46; // [xsp+30h] [xbp-130h]
  DLWDNSTunnel *v47; // [xsp+38h] [xbp-128h]
  __int128 v48; // [xsp+40h] [xbp-120h] BYREF
  __int128 v49; // [xsp+50h] [xbp-110h]
  __int128 v50; // [xsp+60h] [xbp-100h]
  __int128 v51; // [xsp+70h] [xbp-F0h]
  _BYTE v52[128]; // [xsp+80h] [xbp-E0h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  if ( objc_msgSend(v7, "count") )
  {
    if ( objc_msgSend(v7, "count") == (void *)1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v7, "firstObject"));
      objc_msgSend(v6, "setMdns:", objc_msgSend(v8, "isEqualToString:", CFSTR("mdns")));
      objc_release(v8);
    }
    else
    {
      objc_msgSend(v6, "setMdns:", 0);
    }
    v50 = 0u;
    v51 = 0u;
    v48 = 0u;
    v49 = 0u;
    v44 = v7;
    v9 = objc_retain(v7);
    v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v48, v52, 16);
    if ( v10 )
    {
      v11 = v10;
      v12 = *(_QWORD *)v49;
      v46 = v6;
      v47 = self;
      v45 = v9;
      do
      {
        for ( i = 0; i != v11; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v49 != v12 )
            objc_enumerationMutation(v9);
          v14 = *(void **)(*((_QWORD *)&v48 + 1) + 8LL * (_QWORD)i);
          if ( objc_msgSend(v14, "length") )
          {
            if ( !(unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("mdns"))
              || ((unsigned int)objc_msgSend(v6, "mdns") & 1) != 0 )
            {
              if ( (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("system")) )
              {
                v15 = self;
                v16 = v6;
                v17 = 1;
LABEL_18:
                -[DLWDNSTunnel writeDNSQuery:type:](v15, "writeDNSQuery:type:", v16, v17);
                continue;
              }
              if ( (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("$direct")) )
              {
                v15 = self;
                v16 = v6;
                v17 = 2;
                goto LABEL_18;
              }
              v20 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel alterServers](self, "alterServers"));
              v21 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v20, "objectForKeyedSubscript:", v14));
              objc_release(v20);
              if ( v21
                && (v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets")),
                    v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v22, "objectForKeyedSubscript:", v21)),
                    objc_release(v22),
                    v23) )
              {
                if ( ((unsigned int)objc_msgSend(v23, "isAvaiable") & 1) == 0 )
                {
                  v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
                  v25 = (unsigned __int8)-[NSMutableSet containsObject:](v24, "containsObject:", v21);
                  objc_release(v24);
                  v6 = v46;
                  if ( (v25 & 1) != 0 )
                  {
LABEL_37:
                    if ( byte_100804E10 == 1 )
                    {
                      v41 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                      v42 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
                      v43 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "server"));
                      -[DLWLogger log:format:](v41, "log:format:", 3, CFSTR("dns assign send %@ to %@"), v42, v43);
                      objc_release(v43);
                      objc_release(v42);
                      objc_release(v41);
                    }
                    objc_msgSend(v6, "writeTo:type:", v23, CFSTR("assign"));
                    goto LABEL_40;
                  }
LABEL_29:
                  v32 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](v47, "fallbackServers"));
                  v33 = -[NSMutableSet count](v32, "count");
                  objc_release(v32);
                  if ( !v33 )
                    goto LABEL_37;
                  if ( byte_100804E10 == 1 )
                  {
                    v34 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                    v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
                    v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "server"));
                    v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v23, "dnsStatus"));
                    -[DLWLogger log:format:](
                      v34,
                      "log:format:",
                      3,
                      CFSTR("dns assign can not send %@ to %@ => %@"),
                      v35,
                      v36,
                      v37);
                    v38 = v37;
                    v6 = v46;
                    objc_release(v38);
                    objc_release(v36);
                    objc_release(v35);
                    objc_release(v34);
                  }
LABEL_40:
                  self = v47;
                  v9 = v45;
                  if ( (unsigned int)objc_msgSend(v14, "isEqualToString:", CFSTR("syslib")) )
                    -[DLWDNSTunnel writeDNSQuery:type:](v47, "writeDNSQuery:type:", v6, 1);
                  objc_release(v23);
                  objc_release(v21);
                  continue;
                }
              }
              else
              {
                v26 = -[DLWDNSServer initWithAddress:](objc_alloc(&OBJC_CLASS___DLWDNSServer), "initWithAddress:", v14);
                v27 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
                v28 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v26, "uuid"));
                v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v27, "objectForKeyedSubscript:", v28));
                objc_release(v28);
                objc_release(v27);
                if ( v23 )
                {
                  if ( !(unsigned int)objc_msgSend(v23, "isAvaiable") )
                  {
                    v29 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
                    v30 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v26, "uuid"));
                    v31 = (unsigned __int8)-[NSMutableSet containsObject:](v29, "containsObject:", v30);
                    objc_release(v30);
                    objc_release(v29);
                    objc_release(v26);
                    v6 = v46;
                    if ( (v31 & 1) != 0 )
                      goto LABEL_37;
                    goto LABEL_29;
                  }
                }
                else
                {
                  if ( byte_100804E10 == 1 )
                  {
                    v39 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                    v40 = objc_retainAutoreleasedReturnValue(objc_msgSend(v46, "host"));
                    -[DLWLogger log:format:](v39, "log:format:", 3, CFSTR("dns create socket %@ to %@"), v40, v14);
                    objc_release(v40);
                    objc_release(v39);
                  }
                  -[DLWDNSServer setIsAssigned:](v26, "setIsAssigned:", 1);
                  v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel createSocketWithServer:](self, "createSocketWithServer:", v26));
                }
                objc_release(v26);
              }
              v6 = v46;
              goto LABEL_37;
            }
            if ( byte_100804E10 == 1 )
            {
              v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "host"));
              -[DLWLogger log:format:](v18, "log:format:", 1, CFSTR("dns assign skip mixed mdns server for %@"), v19);
              objc_release(v19);
              objc_release(v18);
            }
          }
        }
        v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v48, v52, 16);
      }
      while ( v11 );
    }
    objc_release(v9);
    if ( (unsigned int)objc_msgSend(v6, "count") )
    {
      objc_msgSend(v6, "clear");
    }
    else if ( (unsigned int)objc_msgSend(v6, "mdns") )
    {
      objc_msgSend(v6, "close");
    }
    else
    {
      -[DLWDNSTunnel sendDNSQuery:type:](self, "sendDNSQuery:type:", v6, 3);
    }
    v7 = v44;
  }
  else
  {
    -[DLWDNSTunnel sendDNSQuery:type:](self, "sendDNSQuery:type:", v6, 0);
  }
  objc_release(v7);
  objc_release(v6);
}