// -[DLWDNSTunnel removeAllSockets] @ 0x1000da450 size=0x298
void __cdecl -[DLWDNSTunnel removeAllSockets](DLWDNSTunnel *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x20
  NSMutableDictionary *v5; // x21
  NSMutableSet *v6; // x21
  NSMutableSet *v7; // x21
  NSMutableSet *v8; // x21
  NSMutableSet *v9; // x21
  void *v10; // x0
  void *v11; // x21
  __int64 v12; // x28
  void *i; // x22
  __int64 v14; // x23
  NSMutableDictionary *v15; // x25
  void *v16; // x24
  DLWLogger *v17; // x25
  void *v18; // x26
  void *v19; // x27
  id obj; // [xsp+8h] [xbp-128h]
  __int128 v21; // [xsp+10h] [xbp-120h] BYREF
  __int128 v22; // [xsp+20h] [xbp-110h]
  __int128 v23; // [xsp+30h] [xbp-100h]
  __int128 v24; // [xsp+40h] [xbp-F0h]
  _BYTE v25[128]; // [xsp+50h] [xbp-E0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allKeys](v3, "allKeys"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel alterServers](self, "alterServers"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel systemServers](self, "systemServers"));
  -[NSMutableSet removeAllObjects](v6, "removeAllObjects");
  objc_release(v6);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel directServers](self, "directServers"));
  -[NSMutableSet removeAllObjects](v7, "removeAllObjects");
  objc_release(v7);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel fallbackServers](self, "fallbackServers"));
  -[NSMutableSet removeAllObjects](v8, "removeAllObjects");
  objc_release(v8);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel assignServers](self, "assignServers"));
  -[NSMutableSet removeAllObjects](v9, "removeAllObjects");
  objc_release(v9);
  v23 = 0u;
  v24 = 0u;
  v21 = 0u;
  v22 = 0u;
  obj = objc_retain(v4);
  v10 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v22;
    do
    {
      for ( i = 0; i != v11; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v22 != v12 )
          objc_enumerationMutation(obj);
        v14 = *(_QWORD *)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel dnsSockets](self, "dnsSockets"));
        v16 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v15, "objectForKeyedSubscript:", v14));
        objc_release(v15);
        if ( v16 )
        {
          if ( byte_100804E10 == 1 )
          {
            v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
            v18 = objc_retainAutoreleasedReturnValue(objc_msgSend(v16, "dnsServer"));
            v19 = objc_retainAutoreleasedReturnValue(objc_msgSend(v18, "address"));
            -[DLWLogger log:format:](v17, "log:format:", 3, CFSTR("dns tunnel remove dns socket => %@"), v19);
            objc_release(v19);
            objc_release(v18);
            objc_release(v17);
          }
          -[DLWDNSTunnel removeDnsSocketForKey:](self, "removeDnsSocketForKey:", v14);
        }
        objc_release(v16);
      }
      v11 = objc_msgSend(obj, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    }
    while ( v11 );
  }
  objc_release(obj);
  objc_release(obj);
}