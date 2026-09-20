// -[DLWProxyTunnel removeAllSockets] @ 0x1000aff18 size=0x1f8
void __cdecl -[DLWProxyTunnel removeAllSockets](DLWProxyTunnel *self, SEL a2)
{
  NSMutableDictionary *v3; // x21
  void *v4; // x20
  void *v5; // x0
  void *v6; // x22
  __int64 v7; // x26
  void *i; // x28
  __int64 v9; // x24
  NSMutableDictionary *v10; // x25
  void *v11; // x23
  DLWLogger *v12; // x25
  NSMutableSet *v13; // x24
  NSMutableDictionary *v14; // x19
  __int128 v15; // [xsp+10h] [xbp-120h] BYREF
  __int128 v16; // [xsp+20h] [xbp-110h]
  __int128 v17; // [xsp+30h] [xbp-100h]
  __int128 v18; // [xsp+40h] [xbp-F0h]
  _BYTE v19[128]; // [xsp+50h] [xbp-E0h] BYREF

  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel sockets](self, "sockets"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allKeys](v3, "allKeys"));
  objc_release(v3);
  v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v16;
    do
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v16 != v7 )
          objc_enumerationMutation(v4);
        v9 = *(_QWORD *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)i);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel sockets](self, "sockets"));
        v11 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v10, "objectForKeyedSubscript:", v9));
        objc_release(v10);
        if ( byte_100804E10 == 1 )
        {
          v12 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v12, "log:format:", 3, CFSTR("proxy socket <%@> disconnect"), v9);
          objc_release(v12);
        }
        if ( ((unsigned int)objc_msgSend(v11, "isDisconnected") & 1) == 0 )
        {
          v13 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel closingSockets](self, "closingSockets"));
          -[NSMutableSet addObject:](v13, "addObject:", v11);
          objc_release(v13);
        }
        objc_msgSend(v11, "disconnect");
        objc_release(v11);
      }
      v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    }
    while ( v6 );
  }
  objc_release(v4);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel sockets](self, "sockets"));
  -[NSMutableDictionary removeAllObjects](v14, "removeAllObjects");
  objc_release(v14);
}