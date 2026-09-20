// -[DLWDNSTunnel createSystemSockets] @ 0x1000db2a8 size=0x3b0
void __cdecl -[DLWDNSTunnel createSystemSockets](DLWDNSTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  DLWInterfaceManager *v4; // x20
  id v5; // x21
  void *v6; // x0
  void *v7; // x22
  void *v8; // x20
  __int64 v9; // x26
  void *v10; // x23
  DLWDNSServer *v11; // x24
  id v12; // x25
  NSMutableDictionary *v13; // x27
  id v14; // x28
  void *v15; // x21
  DLWLogger *v16; // x21
  NSString *v17; // x27
  DLWDNSPlainSocket *v18; // x21
  OS_dispatch_queue *v19; // x28
  DLWDNSPlainSocket *v20; // x27
  DLWSentinel *v21; // x21
  NSMutableDictionary *v22; // x21
  NSMutableDictionary *v23; // x21
  NSMutableSet *v24; // x21
  NSMutableSet *v25; // x21
  id obj; // [xsp+10h] [xbp-130h]
  __int64 v27; // [xsp+18h] [xbp-128h]
  __int128 v28; // [xsp+20h] [xbp-120h] BYREF
  __int128 v29; // [xsp+30h] [xbp-110h]
  __int128 v30; // [xsp+40h] [xbp-100h]
  __int128 v31; // [xsp+50h] [xbp-F0h]
  _BYTE v32[128]; // [xsp+60h] [xbp-E0h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("dns tunnel create system sockets"));
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(+[DLWInterfaceManager sharedInstance](&OBJC_CLASS___DLWInterfaceManager, "sharedInstance"));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWInterfaceManager systemDNSServers](v4, "systemDNSServers"));
  objc_release(v4);
  v30 = 0u;
  v31 = 0u;
  v28 = 0u;
  v29 = 0u;
  obj = objc_retain(v5);
  v6 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v28, v32, 16);
  if ( v6 )
  {
    v7 = v6;
    v27 = *(_QWORD *)v29;
    do
    {
      v8 = 0;
      do
      {
        if ( *(_QWORD *)v29 != v27 )
          objc_enumerationMutation(obj);
        v9 = *(_QWORD *)(*((_QWORD *)&v28 + 1) + 8LL * (_QWORD)v8);
        v10 = objc_autoreleasePoolPush();
        v11 = -[DLWDNSServer initWithAddress:](objc_alloc(&OBJC_CLASS___DLWDNSServer), "initWithAddress:", v9);
        v12 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v11, "uuid"));
        v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
        v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer uuid](v11, "uuid"));
        v15 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v13, "objectForKeyedSubscript:", v14));
        objc_release(v15);
        objc_release(v14);
        objc_release(v13);
        if ( !v15 )
        {
          if ( byte_100804E10 == 1 )
          {
            v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v17 = objc_retainAutoreleasedReturnValue(-[DLWDNSServer address](v11, "address"));
            -[DLWLogger log:format:](v16, "log:format:", 3, CFSTR("dns tunnel create system dns socket => %@"), v17);
            objc_release(v17);
            objc_release(v16);
          }
          v18 = objc_alloc(&OBJC_CLASS___DLWDNSPlainSocket);
          v19 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
          v20 = -[DLWDNSBaseSocket initWithDelegate:queue:](v18, "initWithDelegate:queue:", self, v19);
          objc_release(v19);
          v21 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel sentinel](self, "sentinel"));
          -[DLWDNSBaseSocket setSentinel:](v20, "setSentinel:", -[DLWSentinel value](v21, "value"));
          objc_release(v21);
          -[DLWDNSBaseSocket setKeepAlive:](v20, "setKeepAlive:", 1);
          -[DLWDNSPlainSocket connectWithServer:](v20, "connectWithServer:", v11);
          v22 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v22, "setObject:forKeyedSubscript:", v20, v12);
          objc_release(v22);
          v23 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel alterServers](self, "alterServers"));
          -[NSMutableDictionary setObject:forKeyedSubscript:](v23, "setObject:forKeyedSubscript:", v12, v9);
          objc_release(v23);
          objc_release(v20);
        }
        v24 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
        -[NSMutableSet addObject:](v24, "addObject:", v12);
        objc_release(v24);
        v25 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel assignServers](self, "assignServers"));
        -[NSMutableSet addObject:](v25, "addObject:", v12);
        objc_release(v25);
        objc_release(v12);
        objc_release(v11);
        objc_autoreleasePoolPop(v10);
        v8 = (char *)v8 + 1;
      }
      while ( v7 != v8 );
      v7 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v28, v32, 16);
    }
    while ( v7 );
  }
  objc_release(obj);
  objc_release(obj);
}