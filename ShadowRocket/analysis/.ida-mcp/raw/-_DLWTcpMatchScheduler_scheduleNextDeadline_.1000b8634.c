// -[DLWTcpMatchScheduler scheduleNextDeadline] @ 0x1000b8634
void __cdecl -[DLWTcpMatchScheduler scheduleNextDeadline](DLWTcpMatchScheduler *self, SEL a2)
{
  NSMutableDictionary *v3; // x22
  void *v4; // x0
  void *v5; // x23
  NSObject *v6; // x21
  void *v7; // x20
  __int64 v8; // x27
  void *i; // x28
  void *v10; // x25
  NSMutableDictionary *v11; // x26
  void *v12; // x24
  void *v13; // x26
  id v14; // x25
  NSObject *v15; // x20
  OS_dispatch_source *v16; // x21
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+40h] [xbp-E0h] BYREF

  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries", 0));
  v4 = -[NSMutableDictionary countByEnumeratingWithState:objects:count:](
         v3,
         "countByEnumeratingWithState:objects:count:",
         &v17,
         v21,
         16);
  if ( v4 )
  {
    v5 = v4;
    v6 = 0;
    v7 = 0;
    v8 = *(_QWORD *)v18;
    do
    {
      for ( i = 0; i != v5; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v18 != v8 )
          objc_enumerationMutation(v3);
        v10 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
        v11 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler entries](self, "entries"));
        v12 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectForKeyedSubscript:](v11, "objectForKeyedSubscript:", v10));
        objc_release(v11);
        if ( !v6 || (v13 = objc_msgSend(v12, "deadline"), v13 < -[NSObject deadline](v6, "deadline")) )
        {
          v14 = objc_retain(v10);
          objc_release(v7);
          v15 = objc_retain(v12);
          objc_release(v6);
          v6 = v15;
          v7 = v14;
        }
        objc_release(v12);
      }
      v5 = -[NSMutableDictionary countByEnumeratingWithState:objects:count:](
             v3,
             "countByEnumeratingWithState:objects:count:",
             &v17,
             v21,
             16);
    }
    while ( v5 );
    objc_release(v3);
    if ( v6 )
    {
      -[DLWTcpMatchScheduler scheduleTimerAtDeadline:uuid:](
        self,
        "scheduleTimerAtDeadline:uuid:",
        -[NSObject deadline](v6, "deadline"),
        v7);
LABEL_16:
      objc_release(v6);
      goto LABEL_17;
    }
  }
  else
  {
    objc_release(v3);
    v7 = 0;
  }
  -[DLWTcpMatchScheduler setScheduledDeadline:](self, "setScheduledDeadline:", 0);
  -[DLWTcpMatchScheduler setScheduledUUID:](self, "setScheduledUUID:", 0);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
  objc_release(v16);
  if ( v16 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
    dispatch_source_set_timer(v6, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    goto LABEL_16;
  }
LABEL_17:
  objc_release(v7);
}
