// -[DLWDNSQueryScheduler scheduleNextTimer] @ 0x1000a2c94
void __cdecl -[DLWDNSQueryScheduler scheduleNextTimer](DLWDNSQueryScheduler *self, SEL a2)
{
  NSMutableSet *v3; // x20
  void *v4; // x21
  NSMutableSet *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x23
  double v9; // d8
  void *i; // x24
  void *v11; // x22
  double v12; // d0
  double v13; // d0
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
  v4 = -[NSMutableSet count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    v16 = 0u;
    v17 = 0u;
    v14 = 0u;
    v15 = 0u;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries", 0));
    v6 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
           v5,
           "countByEnumeratingWithState:objects:count:",
           &v14,
           v18,
           16);
    if ( v6 )
    {
      v7 = v6;
      v8 = *(_QWORD *)v15;
      v9 = 0.0;
      do
      {
        for ( i = 0; i != v7; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v15 != v8 )
            objc_enumerationMutation(v5);
          v11 = *(void **)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)i);
          if ( (unsigned int)objc_msgSend(v11, "timeoutActive") )
          {
            if ( v9 == 0.0 || (objc_msgSend(v11, "nextRetryTime"), v12 < v9) )
            {
              objc_msgSend(v11, "nextRetryTime");
              v9 = v13;
            }
          }
        }
        v7 = -[NSMutableSet countByEnumeratingWithState:objects:count:](
               v5,
               "countByEnumeratingWithState:objects:count:",
               &v14,
               v18,
               16);
      }
      while ( v7 );
    }
    else
    {
      v9 = 0.0;
    }
    objc_release(v5);
    -[DLWDNSQueryScheduler scheduleTimerAtTime:](self, "scheduleTimerAtTime:", v9);
  }
  else
  {
    -[DLWDNSQueryScheduler cancelTimer](self, "cancelTimer");
  }
}
