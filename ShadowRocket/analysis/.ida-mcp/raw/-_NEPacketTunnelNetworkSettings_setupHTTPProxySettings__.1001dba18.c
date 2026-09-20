// -[NEPacketTunnelNetworkSettings setupHTTPProxySettings:] @ 0x1001dba18 size=0x55c
void __cdecl -[NEPacketTunnelNetworkSettings setupHTTPProxySettings:](
        NEPacketTunnelNetworkSettings *self,
        SEL a2,
        unsigned __int64 a3)
{
  const __CFString *v3; // x20
  id v4; // x21
  id v5; // x21
  unsigned int v6; // w22
  id v7; // x21
  void *v8; // x23
  void *v9; // x22
  __int64 v10; // x1
  DLWLogger *v11; // x22
  void *v12; // x22
  DLWRuleManager *v13; // x23
  id v14; // x24
  id v15; // x23
  void *v16; // x0
  void *v17; // x25
  __int64 v18; // x20
  void *i; // x21
  void *v20; // x27
  void *v21; // x26
  NSCharacterSet *v22; // x28
  void *v23; // x27
  DLWInterfaceManager *v24; // x24
  NSArray *v25; // x25
  NSArray *v26; // x24
  void *v27; // x0
  void *v28; // x26
  __int64 v29; // x19
  void *j; // x21
  void *v31; // x27
  void *v32; // x27
  NSString *v33; // x28
  id v34; // x25
  DLWLogger *v35; // x25
  void *v36; // x25
  DLWRuleManager *v37; // x25
  DLWLogger *v38; // x20
  void *v39; // [xsp+8h] [xbp-1F8h]
  __CFString *v41; // [xsp+18h] [xbp-1E8h]
  __int128 v42; // [xsp+20h] [xbp-1E0h] BYREF
  __int128 v43; // [xsp+30h] [xbp-1D0h]
  __int128 v44; // [xsp+40h] [xbp-1C0h]
  __int128 v45; // [xsp+50h] [xbp-1B0h]
  __int128 v46; // [xsp+60h] [xbp-1A0h] BYREF
  __int128 v47; // [xsp+70h] [xbp-190h]
  __int128 v48; // [xsp+80h] [xbp-180h]
  __int128 v49; // [xsp+90h] [xbp-170h]
  _BYTE v50[128]; // [xsp+A0h] [xbp-160h] BYREF
  _BYTE v51[128]; // [xsp+120h] [xbp-E0h] BYREF

  if ( a3 == 1 )
  {
    v3 = CFSTR("127.0.0.1");
  }
  else if ( a3 == 4 )
  {
    v3 = (const __CFString *)objc_retainAutoreleasedReturnValue((id)sub_1000461D4(self, a2));
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
    v3 = objc_retainAutoreleasedReturnValue(objc_msgSend(v4, "proxyServerAddress"));
    objc_release(v4);
  }
  v5 = objc_retainAutoreleasedReturnValue(+[NSUserDefaults sharedUserDefaults](&OBJC_CLASS___NSUserDefaults, "sharedUserDefaults"));
  v6 = (unsigned int)objc_msgSend(v5, "proxyServerPort");
  objc_release(v5);
  v7 = objc_alloc_init((Class)&OBJC_CLASS___NEProxySettings);
  objc_msgSend(v7, "setHTTPEnabled:", 1);
  v8 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NEProxyServer), "initWithAddress:port:", v3, v6);
  objc_msgSend(v7, "setHTTPServer:", v8);
  objc_release(v8);
  objc_msgSend(v7, "setHTTPSEnabled:", 1);
  v41 = (__CFString *)v3;
  v9 = objc_msgSend(objc_alloc((Class)&OBJC_CLASS___NEProxyServer), "initWithAddress:port:", v3, v6);
  v39 = v7;
  objc_msgSend(v7, "setHTTPSServer:", v9);
  objc_release(v9);
  if ( byte_100804E10 == 1 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v11, "log:format:", 2, CFSTR("tunnel network setup proxy exception list"));
    objc_release(v11);
  }
  v12 = (void *)objc_opt_new(&OBJC_CLASS___NSMutableSet, v10);
  v13 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWRuleManager exceptionDomainList](v13, "exceptionDomainList"));
  objc_release(v13);
  v48 = 0u;
  v49 = 0u;
  v46 = 0u;
  v47 = 0u;
  v15 = objc_retain(v14);
  v16 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
  if ( v16 )
  {
    v17 = v16;
    v18 = *(_QWORD *)v47;
    do
    {
      for ( i = 0; i != v17; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v47 != v18 )
          objc_enumerationMutation(v15);
        v20 = *(void **)(*((_QWORD *)&v46 + 1) + 8LL * (_QWORD)i);
        v21 = objc_autoreleasePoolPush();
        v22 = objc_retainAutoreleasedReturnValue(
                +[NSCharacterSet whitespaceAndNewlineCharacterSet](
                  &OBJC_CLASS___NSCharacterSet,
                  "whitespaceAndNewlineCharacterSet"));
        v23 = objc_retainAutoreleasedReturnValue(objc_msgSend(v20, "stringByTrimmingCharactersInSet:", v22));
        objc_release(v22);
        if ( ((unsigned int)objc_msgSend(v23, "hasSuffix:", CFSTR(".dns")) & 1) == 0 )
          objc_msgSend(v12, "addObject:", v23);
        objc_release(v23);
        objc_autoreleasePoolPop(v21);
      }
      v17 = objc_msgSend(v15, "countByEnumeratingWithState:objects:count:", &v46, v51, 16);
    }
    while ( v17 );
  }
  objc_release(v15);
  v24 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v25 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager DNSServers](v24, "DNSServers"));
  objc_release(v24);
  v44 = 0u;
  v45 = 0u;
  v42 = 0u;
  v43 = 0u;
  v26 = objc_retain(v25);
  v27 = -[NSArray countByEnumeratingWithState:objects:count:](
          v26,
          "countByEnumeratingWithState:objects:count:",
          &v42,
          v50,
          16);
  if ( v27 )
  {
    v28 = v27;
    v29 = *(_QWORD *)v43;
    do
    {
      for ( j = 0; j != v28; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v43 != v29 )
          objc_enumerationMutation(v26);
        v31 = *(void **)(*((_QWORD *)&v42 + 1) + 8LL * (_QWORD)j);
        if ( (unsigned int)objc_msgSend(v31, "isPlain") )
        {
          v32 = objc_retainAutoreleasedReturnValue(objc_msgSend(v31, "host"));
          v33 = objc_retainAutoreleasedReturnValue(+[NSString stringWithFormat:](&OBJC_CLASS___NSString, "stringWithFormat:", CFSTR("%@.dns"), v32));
          objc_msgSend(v12, "addObject:", v33);
          objc_release(v33);
          objc_release(v32);
        }
      }
      v28 = -[NSArray countByEnumeratingWithState:objects:count:](
              v26,
              "countByEnumeratingWithState:objects:count:",
              &v42,
              v50,
              16);
    }
    while ( v28 );
  }
  objc_release(v26);
  v34 = objc_retainAutoreleasedReturnValue((id)sub_100046138());
  objc_msgSend(v12, "addObject:", v34);
  objc_release(v34);
  if ( byte_100804E10 == 1 )
  {
    v35 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v35, "log:format:", 2, CFSTR("tunnel network setup proxy protocol"));
    objc_release(v35);
  }
  v36 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "allObjects"));
  objc_msgSend(v39, "setExceptionList:", v36);
  objc_release(v36);
  v37 = objc_retainAutoreleasedReturnValue(+[DLWRuleManager sharedInstance](&OBJC_CLASS___DLWRuleManager, "sharedInstance"));
  objc_msgSend(
    v39,
    "setExcludeSimpleHostnames:",
    -[DLWRuleManager excludeSimpleHostnames](v37, "excludeSimpleHostnames"));
  objc_release(v37);
  -[NEPacketTunnelNetworkSettings setProxySettings:](self, "setProxySettings:", v39);
  if ( byte_100804E10 == 1 )
  {
    v38 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v38, "log:format:", 2, CFSTR("tunnel network setup http proxy mode"));
    objc_release(v38);
  }
  objc_release(v26);
  objc_release(v15);
  objc_release(v12);
  objc_release(v39);
  objc_release(v41);
}