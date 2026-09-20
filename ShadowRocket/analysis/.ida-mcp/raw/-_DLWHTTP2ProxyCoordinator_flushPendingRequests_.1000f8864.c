// -[DLWHTTP2ProxyCoordinator flushPendingRequests] @ 0x1000f8864
void __cdecl -[DLWHTTP2ProxyCoordinator flushPendingRequests](DLWHTTP2ProxyCoordinator *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  NSMutableDictionary *v5; // x20
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x22
  void *v10; // x23
  __int128 v11; // [xsp+0h] [xbp-100h] BYREF
  __int128 v12; // [xsp+10h] [xbp-F0h]
  __int128 v13; // [xsp+20h] [xbp-E0h]
  __int128 v14; // [xsp+30h] [xbp-D0h]
  _BYTE v15[128]; // [xsp+48h] [xbp-B8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v3, "allValues"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v13 = 0u;
  v14 = 0u;
  v11 = 0u;
  v12 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v12;
    do
    {
      v10 = 0;
      do
      {
        if ( *(_QWORD *)v12 != v9 )
          objc_enumerationMutation(v6);
        -[DLWHTTP2ProxyCoordinator forwardRequest:](
          self,
          "forwardRequest:",
          *(_QWORD *)(*((_QWORD *)&v11 + 1) + 8LL * (_QWORD)v10),
          (_QWORD)v11);
        v10 = (char *)v10 + 1;
      }
      while ( v8 != v10 );
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v11, v15, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  objc_release(v6);
}
