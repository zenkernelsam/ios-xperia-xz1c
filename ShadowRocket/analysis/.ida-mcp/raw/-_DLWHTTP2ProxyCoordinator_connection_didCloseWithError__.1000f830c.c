// -[DLWHTTP2ProxyCoordinator connection:didCloseWithError:] @ 0x1000f830c
void __cdecl -[DLWHTTP2ProxyCoordinator connection:didCloseWithError:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        id a4)
{
  id v5; // x19
  DLWHTTP2ProxyCoordinatorDelegate *v6; // x0
  DLWHTTP2ProxyCoordinatorDelegate *v7; // x21
  NSMutableDictionary *v8; // x23
  void *v9; // x22
  void *v10; // x0
  void *v11; // x23
  __int64 v12; // x24
  void *v13; // x25
  NSMutableDictionary *v14; // x22
  NSMutableDictionary *v15; // x22
  NSMutableDictionary *v16; // x22
  NSMutableDictionary *v17; // x22
  NSMutableSet *v18; // x22
  NSMutableSet *v19; // x20
  __int128 v20; // [xsp+0h] [xbp-110h] BYREF
  __int128 v21; // [xsp+10h] [xbp-100h]
  __int128 v22; // [xsp+20h] [xbp-F0h]
  __int128 v23; // [xsp+30h] [xbp-E0h]
  _BYTE v24[128]; // [xsp+48h] [xbp-C8h] BYREF

  v5 = objc_retain(a4);
  -[DLWHTTP2ProxyCoordinator setIsConnected:](self, "setIsConnected:", 0);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator delegate](self, "delegate"));
  v7 = v6;
  if ( v5 && v6 )
  {
    -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didFailWithError:](v6, "coordinator:didFailWithError:", self, v5);
  }
  else if ( !v6 )
  {
    goto LABEL_13;
  }
  v22 = 0u;
  v23 = 0u;
  v20 = 0u;
  v21 = 0u;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests", 0));
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v8, "allValues"));
  objc_release(v8);
  v10 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
  if ( v10 )
  {
    v11 = v10;
    v12 = *(_QWORD *)v21;
    do
    {
      v13 = 0;
      do
      {
        if ( *(_QWORD *)v21 != v12 )
          objc_enumerationMutation(v9);
        -[DLWHTTP2ProxyCoordinatorDelegate coordinator:didCloseStreamId:](
          v7,
          "coordinator:didCloseStreamId:",
          self,
          objc_msgSend(*(id *)(*((_QWORD *)&v20 + 1) + 8LL * (_QWORD)v13), "clientStreamId"));
        v13 = (char *)v13 + 1;
      }
      while ( v11 != v13 );
      v11 = objc_msgSend(v9, "countByEnumeratingWithState:objects:count:", &v20, v24, 16);
    }
    while ( v11 );
  }
  objc_release(v9);
LABEL_13:
  v14 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator remoteStreamIds](self, "remoteStreamIds"));
  -[NSMutableDictionary removeAllObjects](v14, "removeAllObjects");
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeRequests](self, "activeRequests"));
  -[NSMutableDictionary removeAllObjects](v15, "removeAllObjects");
  objc_release(v15);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator activeResponses](self, "activeResponses"));
  -[NSMutableDictionary removeAllObjects](v16, "removeAllObjects");
  objc_release(v16);
  v17 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator pendingRequests](self, "pendingRequests"));
  -[NSMutableDictionary removeAllObjects](v17, "removeAllObjects");
  objc_release(v17);
  v18 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator connectedHTTP1Streams](self, "connectedHTTP1Streams"));
  -[NSMutableSet removeAllObjects](v18, "removeAllObjects");
  objc_release(v18);
  v19 = objc_retainAutoreleasedReturnValue(-[DLWHTTP2ProxyCoordinator sentHTTP1Requests](self, "sentHTTP1Requests"));
  -[NSMutableSet removeAllObjects](v19, "removeAllObjects");
  objc_release(v19);
  objc_release(v7);
  objc_release(v5);
}
