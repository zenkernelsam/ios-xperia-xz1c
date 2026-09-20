// -[DLWUdpTunnel closeIdleSockets] @ 0x1001ba140 size=0x268
void __cdecl -[DLWUdpTunnel closeIdleSockets](DLWUdpTunnel *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  double Current; // d8
  double v6; // d0
  double v7; // d9
  NSMutableDictionary *v8; // x20
  void *v9; // x21
  id v10; // x20
  void *v11; // x0
  void *v12; // x21
  __int64 v13; // x26
  void *i; // x28
  __int64 v15; // x23
  NSMutableDictionary *v16; // x25
  void *v17; // x24
  double v18; // d0
  DLWLogger *v20; // x25
  __int128 v21; // [xsp+10h] [xbp-130h] BYREF
  __int128 v22; // [xsp+20h] [xbp-120h]
  __int128 v23; // [xsp+30h] [xbp-110h]
  __int128 v24; // [xsp+40h] [xbp-100h]
  _BYTE v25[128]; // [xsp+50h] [xbp-F0h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v4 = -[NSMutableDictionary count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    Current = CFAbsoluteTimeGetCurrent();
    -[DLWUdpTunnel activeTimeout](self, "activeTimeout");
    v7 = v6;
    v8 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allKeys](v8, "allKeys"));
    objc_release(v8);
    v23 = 0u;
    v24 = 0u;
    v21 = 0u;
    v22 = 0u;
    v10 = objc_retain(v9);
    v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v22;
      do
      {
        for ( i = 0; i != v12; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v22 != v13 )
            objc_enumerationMutation(v10);
          v15 = *(_QWORD *)(*((_QWORD *)&v21 + 1) + 8LL * (_QWORD)i);
          v16 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
          v17 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v16, "objectForKeyedSubscript:", v15));
          objc_release(v16);
          if ( v17 )
          {
            objc_msgSend(v17, "lastActive");
            if ( v18 <= 0.0 || Current - v18 >= v7 )
            {
              if ( byte_100804E10 == 1 )
              {
                v20 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                -[DLWLogger log:format:](
                  v20,
                  "log:format:",
                  0,
                  CFSTR("udp tunnel disconnect %@ reason => timeout"),
                  v15);
                objc_release(v20);
              }
              -[DLWUdpTunnel closeSocketForKey:timeout:](self, "closeSocketForKey:timeout:", v15, 1);
            }
          }
          objc_release(v17);
        }
        v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v21, v25, 16);
      }
      while ( v12 );
    }
    objc_release(v10);
    -[DLWUdpTunnel stopIdleTimerIfNeeded](self, "stopIdleTimerIfNeeded");
    objc_release(v10);
  }
  else
  {
    -[DLWUdpTunnel stopIdleTimer](self, "stopIdleTimer");
  }
}