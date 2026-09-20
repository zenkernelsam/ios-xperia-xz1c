// -[DLWDNSTunnel createAllSockets] @ 0x1000dacec size=0x5bc
void __cdecl -[DLWDNSTunnel createAllSockets](DLWDNSTunnel *self, SEL a2)
{
  DLWInterfaceManager *v3; // x20
  NSArray *v4; // x21
  NSArray *v5; // x23
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x20
  void *i; // x22
  id v10; // x0
  DLWInterfaceManager *v11; // x21
  NSArray *v12; // x22
  void *v13; // x0
  void *v14; // x23
  __int64 v15; // x21
  void *j; // x28
  void *v17; // x24
  DLWLogger *v18; // x25
  void *v19; // x26
  void *v20; // x25
  NSMutableSet *v21; // x26
  NSMutableDictionary *v22; // x27
  void *v23; // x26
  id v24; // x0
  DLWInterfaceManager *v25; // x22
  NSArray *v26; // x23
  NSArray *v27; // x22
  void *v28; // x0
  void *v29; // x24
  __int64 v30; // x21
  void *k; // x23
  void *v32; // x25
  DLWLogger *v33; // x26
  void *v34; // x27
  void *v35; // x26
  NSMutableSet *v36; // x27
  NSMutableDictionary *v37; // x28
  void *v38; // x27
  id v39; // x0
  NSMutableSet *v40; // x25
  NSMutableSet *v41; // x23
  void *v42; // x24
  NSMutableSet *v43; // x23
  void *v44; // x24
  NSMutableSet *v45; // x23
  NSMutableSet *v46; // x19
  NSArray *v47; // [xsp+10h] [xbp-2B0h]
  NSArray *obj; // [xsp+18h] [xbp-2A8h]
  __int128 v49; // [xsp+20h] [xbp-2A0h] BYREF
  __int128 v50; // [xsp+30h] [xbp-290h]
  __int128 v51; // [xsp+40h] [xbp-280h]
  __int128 v52; // [xsp+50h] [xbp-270h]
  __int128 v53; // [xsp+60h] [xbp-260h] BYREF
  __int128 v54; // [xsp+70h] [xbp-250h]
  __int128 v55; // [xsp+80h] [xbp-240h]
  __int128 v56; // [xsp+90h] [xbp-230h]
  __int128 v57; // [xsp+A0h] [xbp-220h] BYREF
  __int128 v58; // [xsp+B0h] [xbp-210h]
  __int128 v59; // [xsp+C0h] [xbp-200h]
  __int128 v60; // [xsp+D0h] [xbp-1F0h]
  _BYTE v61[128]; // [xsp+E0h] [xbp-1E0h] BYREF
  _BYTE v62[128]; // [xsp+160h] [xbp-160h] BYREF
  _BYTE v63[128]; // [xsp+1E0h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v4 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager DNSServers](v3, "DNSServers"));
  objc_release(v3);
  v59 = 0u;
  v60 = 0u;
  v57 = 0u;
  v58 = 0u;
  v5 = objc_retain(v4);
  v6 = -[NSArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v57,
         v63,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v58;
    do
    {
      for ( i = 0; i != v7; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v58 != v8 )
          objc_enumerationMutation(v5);
        v10 = objc_unsafeClaimAutoreleasedReturnValue(
                -[DLWDNSTunnel createSocketWithServer:keepAlive:](
                  self,
                  "createSocketWithServer:keepAlive:",
                  *(_QWORD *)(*((_QWORD *)&v57 + 1) + 8LL * (_QWORD)i),
                  1));
      }
      v7 = -[NSArray countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v57,
             v63,
             16);
    }
    while ( v7 );
  }
  v47 = v5;
  objc_release(v5);
  v11 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v12 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager directDNSServers](v11, "directDNSServers"));
  objc_release(v11);
  v55 = 0u;
  v56 = 0u;
  v53 = 0u;
  v54 = 0u;
  obj = objc_retain(v12);
  v13 = -[NSArray countByEnumeratingWithState:objects:count:](
          obj,
          "countByEnumeratingWithState:objects:count:",
          &v53,
          v62,
          16);
  if ( v13 )
  {
    v14 = v13;
    v15 = *(_QWORD *)v54;
    do
    {
      for ( j = 0; j != v14; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v54 != v15 )
          objc_enumerationMutation(obj);
        v17 = *(void **)(*((_QWORD *)&v53 + 1) + 8LL * (_QWORD)j);
        if ( byte_100804E10 == 1 )
        {
          v18 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "address"));
          -[DLWLogger log:format:](v18, "log:format:", 3, CFSTR("dns tunnel create direct server %@"), v19);
          objc_release(v19);
          objc_release(v18);
        }
        v20 = objc_retainAutoreleasedReturnValue(objc_msgSend(v17, "uuid"));
        v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel directServers](self, "directServers"));
        -[NSMutableSet addObject:](v21, "addObject:", v20);
        objc_release(v21);
        v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
        v23 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v22, "objectForKeyedSubscript:", v20));
        objc_release(v22);
        if ( v23 )
        {
          objc_msgSend(v23, "setKeepAlive:", 1);
        }
        else
        {
          objc_msgSend(v17, "setIsAssigned:", 1);
          v24 = objc_unsafeClaimAutoreleasedReturnValue(-[DLWDNSTunnel createSocketWithServer:keepAlive:](self, "createSocketWithServer:keepAlive:", v17, 1));
        }
        objc_release(v23);
        objc_release(v20);
      }
      v14 = -[NSArray countByEnumeratingWithState:objects:count:](
              obj,
              "countByEnumeratingWithState:objects:count:",
              &v53,
              v62,
              16);
    }
    while ( v14 );
  }
  objc_release(obj);
  v25 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v26 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager fallbackDNSServers](v25, "fallbackDNSServers"));
  objc_release(v25);
  v51 = 0u;
  v52 = 0u;
  v49 = 0u;
  v50 = 0u;
  v27 = objc_retain(v26);
  v28 = -[NSArray countByEnumeratingWithState:objects:count:](
          v27,
          "countByEnumeratingWithState:objects:count:",
          &v49,
          v61,
          16);
  if ( v28 )
  {
    v29 = v28;
    v30 = *(_QWORD *)v50;
    do
    {
      for ( k = 0; k != v29; k = (char *)k + 1 )
      {
        if ( *(_QWORD *)v50 != v30 )
          objc_enumerationMutation(v27);
        v32 = *(void **)(*((_QWORD *)&v49 + 1) + 8LL * (_QWORD)k);
        if ( byte_100804E10 == 1 )
        {
          v33 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          v34 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "address"));
          -[DLWLogger log:format:](v33, "log:format:", 3, CFSTR("dns tunnel create fallback server %@"), v34);
          objc_release(v34);
          objc_release(v33);
        }
        v35 = objc_retainAutoreleasedReturnValue(objc_msgSend(v32, "uuid"));
        v36 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
        -[NSMutableSet addObject:](v36, "addObject:", v35);
        objc_release(v36);
        v37 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
        v38 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v37, "objectForKeyedSubscript:", v35));
        objc_release(v37);
        if ( v38 )
        {
          objc_msgSend(v38, "setKeepAlive:", 1);
        }
        else
        {
          objc_msgSend(v32, "setIsAssigned:", 1);
          v39 = objc_unsafeClaimAutoreleasedReturnValue(-[DLWDNSTunnel createSocketWithServer:keepAlive:](self, "createSocketWithServer:keepAlive:", v32, 1));
          v40 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel assignServers](self, "assignServers"));
          -[NSMutableSet addObject:](v40, "addObject:", v35);
          objc_release(v40);
        }
        objc_release(v38);
        objc_release(v35);
      }
      v29 = -[NSArray countByEnumeratingWithState:objects:count:](
              v27,
              "countByEnumeratingWithState:objects:count:",
              &v49,
              v61,
              16);
    }
    while ( v29 );
  }
  objc_release(v27);
  v41 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
  v42 = -[NSMutableSet count](v41, "count");
  objc_release(v41);
  if ( !v42 )
    -[DLWDNSTunnel createSystemSockets](self, "createSystemSockets");
  v43 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
  v44 = -[NSMutableSet count](v43, "count");
  objc_release(v43);
  if ( !v44 )
  {
    v45 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
    v46 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
    -[NSMutableSet setSet:](v45, "setSet:", v46);
    objc_release(v46);
    objc_release(v45);
  }
  objc_release(v27);
  objc_release(obj);
  objc_release(v47);
}