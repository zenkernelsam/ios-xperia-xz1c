// -[DLWDNSIPv6Probe probeWithSystemServers:dnsSockets:completion:] @ 0x10018b8b4 size=0x634
DLWDNSIPv6Probe *__cdecl -[DLWDNSIPv6Probe probeWithSystemServers:dnsSockets:completion:](
        DLWDNSIPv6Probe *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x20
  DLWRuleManager *v9; // x19
  NSString *v10; // x19
  double Current; // d8
  NSString *v12; // x19
  double v13; // d0
  double v14; // d9
  DLWLogger *v15; // x19
  NSString *v16; // x19
  unsigned int v17; // w23
  DLWLogger *v18; // x19
  NSMutableArray *v19; // x19
  void *v20; // x23
  id v21; // x24
  NSMutableArray *v22; // x19
  NSMutableArray *v23; // x19
  void *v24; // x23
  id v25; // x25
  void *v26; // x26
  DLWLogger *v27; // x19
  DLWDNSQuery *v28; // x23
  DLWDNSQueryDelegate *v29; // x19
  DLWDNSQuery *v30; // x25
  OS_dispatch_queue *v31; // x19
  OS_dispatch_queue *v32; // x19
  id v33; // x24
  void *v34; // x26
  __int64 v35; // x22
  void *i; // x21
  void *v37; // x28
  DLWLogger *v38; // x19
  void *v39; // x23
  id v40; // x19
  DLWDNSIPv6Probe *result; // x0
  id v42; // [xsp+10h] [xbp-190h]
  id v43; // [xsp+18h] [xbp-188h]
  void (__fastcall **v44)(id, bool); // [xsp+20h] [xbp-180h]
  NSString *v45; // [xsp+28h] [xbp-178h]
  __int128 v46; // [xsp+30h] [xbp-170h] BYREF
  __int128 v47; // [xsp+40h] [xbp-160h]
  __int128 v48; // [xsp+50h] [xbp-150h]
  __int128 v49; // [xsp+60h] [xbp-140h]
  _QWORD v50[4]; // [xsp+70h] [xbp-130h] BYREF
  id v51; // [xsp+90h] [xbp-110h]
  id v52[2]; // [xsp+98h] [xbp-108h] BYREF
  id location; // [xsp+A8h] [xbp-F8h] BYREF
  _BYTE v54[128]; // [xsp+B0h] [xbp-F0h] BYREF

  v42 = objc_retain(a3);
  v8 = objc_retain(a4);
  v44 = (void (__fastcall **)(id, bool))objc_retain(a5);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v45 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager IPv6PoberServer](v9, "IPv6PoberServer"));
  objc_release(v9);
  v10 = v45;
  if ( -[NSString length](v45, "length") )
  {
    v43 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe probeKeyWithHost:](self, "probeKeyWithHost:", v45));
    Current = CFAbsoluteTimeGetCurrent();
    if ( -[DLWDNSIPv6Probe cacheValid](self, "cacheValid") )
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe cacheKey](self, "cacheKey"));
      if ( -[NSString isEqualToString:](v12, "isEqualToString:", v43) )
      {
        -[DLWDNSIPv6Probe cacheExpireTime](self, "cacheExpireTime");
        v14 = v13;
        objc_release(v12);
        if ( Current < v14 )
        {
          if ( byte_100804E10 == 1 )
          {
            v15 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            -[DLWLogger log:format:](
              v15,
              "log:format:",
              3,
              CFSTR("dns tunnel test ipv6 cache hit => %d"),
              -[DLWDNSIPv6Probe cacheResult](self, "cacheResult"));
            objc_release(v15);
          }
          v44[2](v44, -[DLWDNSIPv6Probe cacheResult](self, "cacheResult"));
LABEL_28:
          objc_release(v43);
          v10 = v45;
          goto LABEL_29;
        }
      }
      else
      {
        objc_release(v12);
      }
    }
    v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe inFlightKey](self, "inFlightKey"));
    v17 = -[NSString isEqualToString:](v16, "isEqualToString:", v43);
    objc_release(v16);
    if ( v17 )
    {
      if ( byte_100804E10 == 1 )
      {
        v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns tunnel test ipv6 already in flight"));
        objc_release(v18);
      }
      v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe completions](self, "completions"));
      v20 = objc_msgSend(v44, "copy");
      v21 = objc_retainBlock(v20);
      -[NSMutableArray addObject:](v19, "addObject:", v21);
      objc_release(v21);
      objc_release(v20);
      objc_release(v19);
    }
    else
    {
      -[DLWDNSIPv6Probe cancelActiveQuery](self, "cancelActiveQuery");
      v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe completions](self, "completions"));
      -[NSMutableArray removeAllObjects](v22, "removeAllObjects");
      objc_release(v22);
      v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe completions](self, "completions"));
      v24 = objc_msgSend(v44, "copy");
      v25 = objc_retainBlock(v24);
      -[NSMutableArray addObject:](v23, "addObject:", v25);
      objc_release(v25);
      objc_release(v24);
      objc_release(v23);
      -[DLWDNSIPv6Probe setInFlightKey:](self, "setInFlightKey:", v43);
      -[DLWDNSIPv6Probe setGeneration:](
        self,
        "setGeneration:",
        (char *)-[DLWDNSIPv6Probe generation](self, "generation") + 1);
      v26 = -[DLWDNSIPv6Probe generation](self, "generation");
      if ( byte_100804E10 == 1 )
      {
        v27 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](v27, "log:format:", 3, CFSTR("dns tunnel test ipv6 server => %@"), v45);
        objc_release(v27);
      }
      v28 = objc_alloc(&OBJC_CLASS___DLWDNSQuery);
      v29 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe queryDelegate](self, "queryDelegate"));
      v30 = -[DLWDNSQuery initWithDelegate:host:](v28, "initWithDelegate:host:", v29, v45);
      objc_release(v29);
      -[DLWDNSIPv6Probe setActiveQuery:](self, "setActiveQuery:", v30);
      objc_initWeak(&location, self);
      v50[0] = _NSConcreteStackBlock;
      v50[1] = 3254779904LL;
      v50[2] = sub_10018BF24;
      v50[3] = &unk_10071D458;
      objc_copyWeak(v52, &location);
      v51 = objc_retain(v43);
      v52[1] = v26;
      v31 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe queue](self, "queue"));
      -[DLWDNSQuery transferBlock:queue:](v30, "transferBlock:queue:", v50, v31);
      objc_release(v31);
      v32 = objc_retainAutoreleasedReturnValue(-[DLWDNSIPv6Probe queue](self, "queue"));
      -[DLWDNSQuery startWithQueue:](v30, "startWithQueue:", v32);
      objc_release(v32);
      -[DLWDNSQuery setSupportsIPv4:](v30, "setSupportsIPv4:", 0);
      -[DLWDNSQuery setSupportsIPv6:](v30, "setSupportsIPv6:", 1);
      v48 = 0u;
      v49 = 0u;
      v46 = 0u;
      v47 = 0u;
      v33 = objc_retain(v42);
      v34 = objc_msgSend(v33, "countByEnumeratingWithState:objects:count:", &v46, v54, 16);
      if ( v34 )
      {
        v35 = *(_QWORD *)v47;
        do
        {
          for ( i = 0; i != v34; i = (char *)i + 1 )
          {
            if ( *(_QWORD *)v47 != v35 )
              objc_enumerationMutation(v33);
            v37 = objc_retainAutoreleasedReturnValue(objc_msgSend(v8, "objectForKeyedSubscript:", *(_QWORD *)(*((_QWORD *)&v46 + 1) + 8LL * (_QWORD)i)));
            if ( v37 )
            {
              if ( byte_100804E10 == 1 )
              {
                v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                v39 = objc_retainAutoreleasedReturnValue(objc_msgSend(v37, "server"));
                -[DLWLogger log:format:](
                  v38,
                  "log:format:",
                  3,
                  CFSTR("dns tunnel dns test send ipv6 %@ to %@"),
                  v45,
                  v39);
                objc_release(v39);
                objc_release(v38);
              }
              v40 = objc_retainAutoreleasedReturnValue(-[DLWDNSQuery aaaaData](v30, "aaaaData"));
              objc_msgSend(v37, "writeDNSData:type:", v40, 28);
              objc_release(v40);
            }
            objc_release(v37);
          }
          v34 = objc_msgSend(v33, "countByEnumeratingWithState:objects:count:", &v46, v54, 16);
        }
        while ( v34 );
      }
      objc_release(v33);
      -[DLWDNSQuery clear](v30, "clear");
      objc_release(v51);
      objc_destroyWeak(v52);
      objc_destroyWeak(&location);
      objc_release(v30);
    }
    goto LABEL_28;
  }
  v44[2](v44, 0);
LABEL_29:
  objc_release(v10);
  objc_release(v44);
  objc_release(v8);
  objc_release(v42);
  return result;
}