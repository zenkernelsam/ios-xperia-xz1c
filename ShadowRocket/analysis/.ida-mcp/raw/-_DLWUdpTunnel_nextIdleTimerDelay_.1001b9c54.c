// -[DLWUdpTunnel nextIdleTimerDelay] @ 0x1001b9c54 size=0x1a0
double __cdecl -[DLWUdpTunnel nextIdleTimerDelay](DLWUdpTunnel *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  double v5; // d8
  double Current; // d9
  double v7; // d0
  double v8; // d10
  NSMutableDictionary *v9; // x20
  void *v10; // x19
  void *v11; // x0
  void *v12; // x20
  __int64 v13; // x21
  double v14; // d11
  void *i; // x22
  double v16; // d0
  double v17; // d0
  __int128 v19; // [xsp+0h] [xbp-120h] BYREF
  __int128 v20; // [xsp+10h] [xbp-110h]
  __int128 v21; // [xsp+20h] [xbp-100h]
  __int128 v22; // [xsp+30h] [xbp-F0h]
  _BYTE v23[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
  v4 = -[NSMutableDictionary count](v3, "count");
  objc_release(v3);
  v5 = 0.0;
  if ( v4 )
  {
    Current = CFAbsoluteTimeGetCurrent();
    -[DLWUdpTunnel activeTimeout](self, "activeTimeout");
    v8 = v7;
    v19 = 0u;
    v20 = 0u;
    v21 = 0u;
    v22 = 0u;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets", 0));
    v10 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary objectEnumerator](v9, "objectEnumerator"));
    objc_release(v9);
    v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v20;
      v14 = v8;
      while ( 2 )
      {
        for ( i = 0; i != v12; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v20 != v13 )
            objc_enumerationMutation(v10);
          objc_msgSend(*(id *)(*((_QWORD *)&v19 + 1) + 8LL * (_QWORD)i), "lastActive");
          if ( v16 <= 0.0 )
          {
            objc_release(v10);
            return v5;
          }
          v17 = v8 - (Current - v16);
          if ( v17 < v14 )
            v14 = v17;
        }
        v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v19, v23, 16);
        if ( v12 )
          continue;
        break;
      }
    }
    else
    {
      v14 = v8;
    }
    objc_release(v10);
    if ( v14 >= 0.0 )
      return v14;
    else
      return 0.0;
  }
  return v5;
}