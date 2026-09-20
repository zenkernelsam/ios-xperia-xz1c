// -[DLWNetworkPath lookupDNSServers] @ 0x100036770
bool __cdecl -[DLWNetworkPath lookupDNSServers](DLWNetworkPath *self, SEL a2)
{
  __res_9_state *v3; // x22
  DLWLogger *v4; // x20
  bool v5; // w19
  id v6; // x23
  id v7; // x24
  NSSet *v8; // x21
  __int64 nscount; // x23
  res_9_sockaddr_union *v10; // x19
  int v11; // w0
  __int64 v12; // x23
  __int64 v13; // x24
  __int64 v14; // x20
  char *v15; // x26
  void *v16; // x27
  int v17; // w8
  DLWLogger *v18; // x28
  DLWLogger *v19; // x25
  void *v20; // x0
  DLWLogger *v21; // x25
  DLWLogger *v22; // x25
  void *v23; // x22
  DLWNetworkPath *v24; // x19
  DLWLogger *v25; // x22
  NSArray *v26; // x22
  DLWNetworkPath *v28; // [xsp+38h] [xbp-A8h]
  char v29; // [xsp+44h] [xbp-9Ch]
  void *v30; // [xsp+48h] [xbp-98h]
  const __CFString *v31; // [xsp+50h] [xbp-90h] BYREF
  char v32[46]; // [xsp+5Ah] [xbp-86h] BYREF

  v3 = (__res_9_state *)malloc(0x228u);
  if ( !res_9_ninit(v3) )
  {
    v28 = self;
    v30 = objc_retainAutoreleasedReturnValue(+[NSMutableSet set](&OBJC_CLASS___NSMutableSet, "set"));
    v6 = objc_retainAutoreleasedReturnValue((id)sub_1000461C8());
    v7 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
    v8 = objc_retainAutoreleasedReturnValue(
           +[NSSet setWithObjects:](
             &OBJC_CLASS___NSSet,
             "setWithObjects:",
             CFSTR("127.0.0.1"),
             v6,
             v7,
             CFSTR("0.0.0.0"),
             CFSTR("::1"),
             0));
    objc_release(v7);
    objc_release(v6);
    nscount = v3->nscount;
    v10 = (res_9_sockaddr_union *)malloc(nscount << 7);
    v11 = res_9_getservers(v3, v10, nscount);
    if ( v11 >= 1 )
    {
      v29 = 0;
      v12 = 0;
      v13 = 0;
      v14 = (unsigned int)v11;
      v15 = &v10->__space[4];
      while ( 1 )
      {
        v16 = objc_autoreleasePoolPush();
        v17 = (unsigned __int8)*(v15 - 3);
        if ( v17 == 30 )
        {
          if ( v12 != 2 )
          {
            inet_ntop(30, v15 + 4, v32, 0x2Eu);
            v18 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v32));
            v20 = -[DLWLogger rangeOfString:](v18, "rangeOfString:", CFSTR("%"));
            if ( v20 != (void *)0x7FFFFFFFFFFFFFFFLL )
            {
              v21 = objc_retainAutoreleasedReturnValue(-[DLWLogger substringToIndex:](v18, "substringToIndex:", v20));
              objc_release(v18);
              v18 = v21;
            }
            if ( byte_100804E10 == 1 )
            {
              v22 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v22,
                "log:format:",
                3,
                CFSTR("network manager system dns ipv6 server => %@"),
                v18);
              objc_release(v22);
            }
            if ( !-[NSSet containsObject:](v8, "containsObject:", v18) )
            {
              if ( (v29 & 1) != 0
                || ((unsigned int)-[DLWLogger isEqualToString:](v18, "isEqualToString:", CFSTR("fe80::1")) & 1) == 0 )
              {
                ++v12;
                objc_msgSend(v30, "addObject:", v18);
              }
              else
              {
                v29 = 1;
              }
            }
            goto LABEL_26;
          }
        }
        else if ( v17 == 2 )
        {
          if ( v13 != 2 )
          {
            inet_ntop(2, v15, v32, 0x10u);
            v18 = objc_retainAutoreleasedReturnValue(+[NSString stringWithUTF8String:](&OBJC_CLASS___NSString, "stringWithUTF8String:", v32));
            if ( byte_100804E10 == 1 )
            {
              v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v19,
                "log:format:",
                3,
                CFSTR("network manager system dns ipv4 server => %@"),
                v18);
              objc_release(v19);
            }
            if ( !-[NSSet containsObject:](v8, "containsObject:", v18) )
            {
              objc_msgSend(v30, "addObject:", v18);
              ++v13;
            }
            goto LABEL_26;
          }
        }
        else if ( byte_100804E10 == 1 )
        {
          v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v18, "log:format:", 0, CFSTR("network manager undefined family."));
LABEL_26:
          objc_release(v18);
        }
        objc_autoreleasePoolPop(v16);
        v15 += 128;
        if ( !--v14 )
          goto LABEL_30;
      }
    }
    v13 = 0;
    v12 = 0;
    v29 = 0;
LABEL_30:
    free(v10);
    res_9_ndestroy(v3);
    free(v3);
    if ( objc_msgSend(v30, "count") )
    {
      v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v30, "allObjects"));
      v24 = v28;
      -[DLWNetworkPath setDnsServers:](v28, "setDnsServers:", v23);
      objc_release(v23);
      if ( v13 || byte_100804E10 != 1 )
        goto LABEL_38;
      v25 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v25, "log:format:", 3, CFSTR("network manager interface no ipv4 dns"));
    }
    else
    {
      v24 = v28;
      if ( (v29 & 1) == 0 )
      {
        -[DLWNetworkPath setDnsServers:](v28, "setDnsServers:", __NSArray0__);
        goto LABEL_38;
      }
      v31 = CFSTR("fe80::1");
      v25 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v31, 1));
      -[DLWNetworkPath setDnsServers:](v28, "setDnsServers:", v25);
    }
    objc_release(v25);
LABEL_38:
    -[DLWNetworkPath setCountDNS4:](v24, "setCountDNS4:", v13);
    -[DLWNetworkPath setCountDNS6:](v24, "setCountDNS6:", v12);
    v26 = objc_retainAutoreleasedReturnValue(-[DLWNetworkPath dnsServers](v24, "dnsServers"));
    v5 = -[NSArray count](v26, "count") != 0;
    objc_release(v26);
    objc_release(v8);
    objc_release(v30);
    return v5;
  }
  if ( byte_100804E10 == 1 )
  {
    v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v4, "log:format:", 0, CFSTR("network manager res_ninit error"));
    objc_release(v4);
  }
  -[DLWNetworkPath setDnsServers:](self, "setDnsServers:", __NSArray0__);
  free(v3);
  return 0;
}
