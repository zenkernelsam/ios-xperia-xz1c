// -[DLWTcpMatchScheduler timerDidFire] @ 0x1000b8a70
void __cdecl -[DLWTcpMatchScheduler timerDidFire](DLWTcpMatchScheduler *self, SEL a2)
{
  dispatch_time_t v3; // x20
  NSMutableDictionary *v4; // x21
  void *v5; // x0
  void *v6; // x23
  void *v7; // x22
  __int64 v8; // x27
  void *i; // x28
  __int64 v10; // x25
  NSMutableDictionary *v11; // x26
  void *v12; // x24
  id v13; // x21
  void *v14; // x0
  void *v15; // x22
  __int64 v16; // x26
  void *j; // x28
  __int64 v18; // x23
  NSMutableDictionary *v19; // x25
  void *v20; // x24
  NSMutableDictionary *v21; // x25
  DLWTcpTunnel *v22; // x25
  __int128 v23; // [xsp+0h] [xbp-1E0h] BYREF
  __int128 v24; // [xsp+10h] [xbp-1D0h]
  __int128 v25; // [xsp+20h] [xbp-1C0h]
  __int128 v26; // [xsp+30h] [xbp-1B0h]
  __int128 v27; // [xsp+40h] [xbp-1A0h] BYREF
  __int128 v28; // [xsp+50h] [xbp-190h]
  __int128 v29; // [xsp+60h] [xbp-180h]
  __int128 v30; // [xsp+70h] [xbp-170h]
  _BYTE v31[128]; // [xsp+80h] [xbp-160h] BYREF
  _BYTE v32[128]; // [xsp+100h] [xbp-E0h] BYREF

  -[DLWTcpMatchScheduler setScheduledDeadline:](self, "setScheduledDeadline:", 0);
  -[DLWTcpMatchScheduler setScheduledUUID:](self, "setScheduledUUID:", 0);
  v3 = dispatch_time(0, 0);
  v27 = 0u;
  v28 = 0u;
  v29 = 0u;
  v30 = 0u;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
  v5 = -[NSMutableDictionary countByEnumeratingWithState:objects:count:](
         v4,
         "countByEnumeratingWithState:objects:count:",
         &v27,
         v32,
         16);
  if ( v5 )
  {
    v6 = v5;
    v7 = 0;
    v8 = *(_QWORD *)v28;
    do
    {
      for ( i = 0; i != v6; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v28 != v8 )
          objc_enumerationMutation(v4);
        v10 = *(_QWORD *)(*((_QWORD *)&v27 + 1) + 8LL * (_QWORD)i);
        v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
        v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v10));
        objc_release(v11);
        if ( (unsigned __int64)objc_msgSend(v12, "deadline") <= v3 )
        {
          if ( !v7 )
            v7 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
          objc_msgSend(v7, "addObject:", v10);
        }
        objc_release(v12);
      }
      v6 = -[NSMutableDictionary countByEnumeratingWithState:objects:count:](
             v4,
             "countByEnumeratingWithState:objects:count:",
             &v27,
             v32,
             16);
    }
    while ( v6 );
  }
  else
  {
    v7 = 0;
  }
  objc_release(v4);
  v25 = 0u;
  v26 = 0u;
  v23 = 0u;
  v24 = 0u;
  v13 = objc_retain(v7);
  v14 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v23, v31, 16);
  if ( v14 )
  {
    v15 = v14;
    v16 = *(_QWORD *)v24;
    do
    {
      for ( j = 0; j != v15; j = (char *)j + 1 )
      {
        if ( *(_QWORD *)v24 != v16 )
          objc_enumerationMutation(v13);
        v18 = *(_QWORD *)(*((_QWORD *)&v23 + 1) + 8LL * (_QWORD)j);
        v19 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries", (_QWORD)v23));
        v20 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v19, "objectForKeyedSubscript:", v18));
        objc_release(v19);
        if ( v20 && (unsigned __int64)objc_msgSend(v20, "deadline") <= v3 )
        {
          v21 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
          -[NSMutableDictionary removeObjectForKey:](v21, "removeObjectForKey:", v18);
          objc_release(v21);
          v22 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
          -[DLWTcpTunnel tcpMatchTimerDidFireForUUID:](v22, "tcpMatchTimerDidFireForUUID:", v18);
          objc_release(v22);
        }
        objc_release(v20);
      }
      v15 = objc_msgSend(v13, "countByEnumeratingWithState:objects:count:", &v23, v31, 16);
    }
    while ( v15 );
  }
  objc_release(v13);
  -[DLWTcpMatchScheduler scheduleNextDeadline](self, "scheduleNextDeadline");
  objc_release(v13);
}
