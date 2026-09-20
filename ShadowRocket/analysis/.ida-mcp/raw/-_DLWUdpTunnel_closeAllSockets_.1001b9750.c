// -[DLWUdpTunnel closeAllSockets] @ 0x1001b9750 size=0x1a0
void __cdecl -[DLWUdpTunnel closeAllSockets](DLWUdpTunnel *self, SEL a2)
{
  DLWLogger *v3; // x20
  GCDExpiringKeySet *v4; // x20
  NSMutableDictionary *v5; // x21
  void *v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x22
  void *i; // x23
  NSMutableDictionary *v11; // x20
  __int128 v12; // [xsp+0h] [xbp-100h] BYREF
  __int128 v13; // [xsp+10h] [xbp-F0h]
  __int128 v14; // [xsp+20h] [xbp-E0h]
  __int128 v15; // [xsp+30h] [xbp-D0h]
  _BYTE v16[128]; // [xsp+48h] [xbp-B8h] BYREF

  if ( byte_100804E10 == 1 )
  {
    v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v3, "log:format:", 3, CFSTR("udp tunnel close relay sockets"));
    objc_release(v3);
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel rejectCache](self, "rejectCache"));
  -[GCDExpiringKeySet removeAllObjects](v4, "removeAllObjects");
  objc_release(v4);
  v14 = 0u;
  v15 = 0u;
  v12 = 0u;
  v13 = 0u;
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets", 0));
  v6 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](v5, "objectEnumerator"));
  objc_release(v5);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v13;
    do
    {
      for ( i = 0; i != v8; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v13 != v9 )
          objc_enumerationMutation(v6);
        objc_msgSend(*(id *)(*((_QWORD *)&v12 + 1) + 8LL * (_QWORD)i), "close");
      }
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v12, v16, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  -[NSMutableDictionary removeAllObjects](v11, "removeAllObjects");
  objc_release(v11);
  -[DLWUdpTunnel stopIdleTimer](self, "stopIdleTimer");
}