// -[DLWDNSQueryScheduler removeAllQueries] @ 0x1000a31d0
void __cdecl -[DLWDNSQueryScheduler removeAllQueries](DLWDNSQueryScheduler *self, SEL a2)
{
  NSMutableSet *v3; // x21
  void *v4; // x20
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x22
  void *v8; // x23
  NSMutableSet *v9; // x20
  __int128 v10; // [xsp+0h] [xbp-100h] BYREF
  __int128 v11; // [xsp+10h] [xbp-F0h]
  __int128 v12; // [xsp+20h] [xbp-E0h]
  __int128 v13; // [xsp+30h] [xbp-D0h]
  _BYTE v14[128]; // [xsp+48h] [xbp-B8h] BYREF

  v10 = 0u;
  v11 = 0u;
  v12 = 0u;
  v13 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries", 0));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableSet allObjects](v3, "allObjects"));
  objc_release(v3);
  v5 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v10, v14, 16);
  if ( v5 )
  {
    v6 = v5;
    v7 = *(_QWORD *)v11;
    do
    {
      v8 = 0;
      do
      {
        if ( *(_QWORD *)v11 != v7 )
          objc_enumerationMutation(v4);
        objc_msgSend(*(id *)(*((_QWORD *)&v10 + 1) + 8LL * (_QWORD)v8), "endQueryTimeout");
        v8 = (char *)v8 + 1;
      }
      while ( v6 != v8 );
      v6 = objc_msgSend(v4, "countByEnumeratingWithState:objects:count:", &v10, v14, 16);
    }
    while ( v6 );
  }
  objc_release(v4);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queries](self, "queries"));
  -[NSMutableSet removeAllObjects](v9, "removeAllObjects");
  objc_release(v9);
  -[DLWDNSQueryScheduler cancelTimer](self, "cancelTimer");
}
