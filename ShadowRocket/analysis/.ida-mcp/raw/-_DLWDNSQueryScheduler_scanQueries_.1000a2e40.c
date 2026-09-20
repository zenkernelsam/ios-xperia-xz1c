// -[DLWDNSQueryScheduler scanQueries] @ 0x1000a2e40
void __cdecl -[DLWDNSQueryScheduler scanQueries](DLWDNSQueryScheduler *self, SEL a2)
{
  NSMutableSet *v3; // x20
  void *v4; // x21
  double Current; // d8
  NSMutableSet *v6; // x20
  void *v7; // x21
  id v8; // x20
  void *v9; // x0
  void *v10; // x21
  __int64 v11; // x23
  void *i; // x24
  void *v13; // x22
  NSMutableSet *v14; // x21
  void *v15; // x22
  __int128 v16; // [xsp+0h] [xbp-120h] BYREF
  __int128 v17; // [xsp+10h] [xbp-110h]
  __int128 v18; // [xsp+20h] [xbp-100h]
  __int128 v19; // [xsp+30h] [xbp-F0h]
  _BYTE v20[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
  v4 = -[NSMutableSet count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    Current = CFAbsoluteTimeGetCurrent();
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
    v7 = objc_retainAutoreleasedReturnValue(-[NSMutableSet allObjects](v6, "allObjects"));
    objc_release(v6);
    v18 = 0u;
    v19 = 0u;
    v16 = 0u;
    v17 = 0u;
    v8 = objc_retain(v7);
    v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v17;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v17 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v16 + 1) + 8LL * (_QWORD)i);
          if ( (unsigned int)objc_msgSend(v13, "shouldFireTimeoutAtTime:", Current, (_QWORD)v16) )
            objc_msgSend(v13, "fireTimeoutAtTime:", Current);
        }
        v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
      }
      while ( v10 );
    }
    objc_release(v8);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
    v15 = -[NSMutableSet count](v14, "count");
    objc_release(v14);
    if ( v15 )
      -[DLWDNSQueryScheduler scheduleNextTimer](self, "scheduleNextTimer");
    else
      -[DLWDNSQueryScheduler cancelTimer](self, "cancelTimer");
    objc_release(v8);
  }
  else
  {
    -[DLWDNSQueryScheduler cancelTimer](self, "cancelTimer");
  }
}
