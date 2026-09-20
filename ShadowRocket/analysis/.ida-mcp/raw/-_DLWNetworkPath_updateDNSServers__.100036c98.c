// -[DLWNetworkPath updateDNSServers:] @ 0x100036c98
void __cdecl -[DLWNetworkPath updateDNSServers:](DLWNetworkPath *self, SEL a2, id a3)
{
  id v3; // x19
  __int64 v4; // x1
  id v5; // x22
  id v6; // x23
  NSArray *v7; // x21
  void *v8; // x0
  void *v9; // x25
  unsigned __int64 v10; // x24
  __int64 v11; // x23
  void *v12; // x22
  void *v13; // x19
  void *v14; // x28
  id v15; // x20
  void *v16; // x0
  void *v17; // x19
  DLWLogger *v18; // x19
  DLWLogger *v19; // x19
  void *v20; // x0
  void *v21; // x19
  DLWNetworkPath *v22; // x20
  DLWLogger *v23; // x19
  char v25; // [xsp+14h] [xbp-16Ch]
  void *v26; // [xsp+18h] [xbp-168h]
  unsigned __int64 v27; // [xsp+20h] [xbp-160h]
  id obj; // [xsp+28h] [xbp-158h]
  __int128 v29; // [xsp+30h] [xbp-150h] BYREF
  __int128 v30; // [xsp+40h] [xbp-140h]
  __int128 v31; // [xsp+50h] [xbp-130h]
  __int128 v32; // [xsp+60h] [xbp-120h]
  const __CFString *v33; // [xsp+70h] [xbp-110h] BYREF
  _BYTE v34[128]; // [xsp+78h] [xbp-108h] BYREF
  _QWORD v35[5]; // [xsp+F8h] [xbp-88h] BYREF

  v3 = objc_retain(a3);
  v26 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v4);
  v35[0] = CFSTR("127.0.0.1");
  v5 = objc_retainAutoreleasedReturnValue((id)sub_1000461C8());
  v35[1] = v5;
  v6 = objc_retainAutoreleasedReturnValue((id)sub_1000461BC());
  v35[2] = v6;
  v35[3] = CFSTR("0.0.0.0");
  v35[4] = CFSTR("::1");
  v7 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", v35, 5));
  objc_release(v6);
  objc_release(v5);
  v31 = 0u;
  v32 = 0u;
  v29 = 0u;
  v30 = 0u;
  obj = objc_retain(v3);
  v8 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v29, v34, 16);
  if ( !v8 )
  {
    v27 = 0;
    v10 = 0;
    v25 = 0;
    goto LABEL_31;
  }
  v9 = v8;
  v27 = 0;
  v10 = 0;
  v25 = 0;
  v11 = *(_QWORD *)v30;
  do
  {
    v12 = 0;
    do
    {
      if ( *(_QWORD *)v30 != v11 )
        objc_enumerationMutation(obj);
      v13 = *(void **)(*((_QWORD *)&v29 + 1) + 8LL * (_QWORD)v12);
      v14 = objc_autoreleasePoolPush();
      v15 = objc_retain(v13);
      v16 = objc_msgSend(v15, "rangeOfString:", CFSTR("%"));
      if ( v16 != (void *)0x7FFFFFFFFFFFFFFFLL )
      {
        v17 = objc_retainAutoreleasedReturnValue(objc_msgSend(v15, "substringToIndex:", v16));
        objc_release(v15);
        v15 = v17;
      }
      if ( !-[NSArray containsObject:](v7, "containsObject:", v15) )
      {
        if ( (unsigned int)objc_msgSend(v15, "containsString:", CFSTR(":")) )
        {
          if ( (v25 & 1) == 0 && ((unsigned int)objc_msgSend(v15, "isEqualToString:", CFSTR("fe80::1")) & 1) != 0 )
          {
            v25 = 1;
            goto LABEL_9;
          }
          if ( v27 <= 1 )
          {
            if ( ((unsigned int)objc_msgSend(v26, "containsObject:", v15) & 1) != 0 )
              goto LABEL_9;
            if ( byte_100804E10 == 1 )
            {
              v19 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v19,
                "log:format:",
                3,
                CFSTR("network manager system dns ipv6 server => %@"),
                v15);
              objc_release(v19);
            }
            ++v27;
            goto LABEL_25;
          }
          v27 = 2;
        }
        else
        {
          if ( v10 <= 1 )
          {
            if ( ((unsigned int)objc_msgSend(v26, "containsObject:", v15) & 1) != 0 )
              goto LABEL_9;
            if ( byte_100804E10 == 1 )
            {
              v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
              -[DLWLogger log:format:](
                v18,
                "log:format:",
                3,
                CFSTR("network manager system dns ipv4 server => %@"),
                v15);
              objc_release(v18);
            }
            ++v10;
LABEL_25:
            objc_msgSend(v26, "addObject:", v15);
            goto LABEL_9;
          }
          v10 = 2;
        }
      }
LABEL_9:
      objc_release(v15);
      objc_autoreleasePoolPop(v14);
      v12 = (char *)v12 + 1;
    }
    while ( v9 != v12 );
    v20 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v29, v34, 16);
    v9 = v20;
  }
  while ( v20 );
LABEL_31:
  objc_release(obj);
  if ( objc_msgSend(v26, "count") )
  {
    v21 = objc_retainAutoreleasedReturnValue(objc_msgSend(v26, "allObjects"));
    v22 = self;
    -[DLWNetworkPath setDnsServers:](self, "setDnsServers:", v21);
    objc_release(v21);
    if ( !v10 && byte_100804E10 == 1 )
    {
      v23 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v23, "log:format:", 3, CFSTR("network manager interface no ipv4 dns"));
      goto LABEL_37;
    }
  }
  else
  {
    v22 = self;
    if ( (v25 & 1) != 0 )
    {
      v33 = CFSTR("fe80::1");
      v23 = objc_retainAutoreleasedReturnValue(+[NSArray arrayWithObjects:count:](&OBJC_CLASS___NSArray, "arrayWithObjects:count:", &v33, 1));
      -[DLWNetworkPath setDnsServers:](self, "setDnsServers:", v23);
LABEL_37:
      objc_release(v23);
    }
    else
    {
      -[DLWNetworkPath setDnsServers:](self, "setDnsServers:", __NSArray0__);
    }
  }
  -[DLWNetworkPath setCountDNS4:](v22, "setCountDNS4:", v10);
  -[DLWNetworkPath setCountDNS6:](v22, "setCountDNS6:", v27);
  objc_release(v7);
  objc_release(v26);
  objc_release(obj);
}
