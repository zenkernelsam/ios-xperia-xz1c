// -[DLWTunnelControlChannel stopOnQueue] @ 0x1001dd474 size=0x230
void __cdecl -[DLWTunnelControlChannel stopOnQueue](DLWTunnelControlChannel *self, SEL a2)
{
  NSMutableDictionary *v3; // x20
  void *v4; // x21
  NSMutableDictionary *v5; // x20
  id v6; // x20
  id v7; // x21
  void *v8; // x0
  void *v9; // x22
  __int64 v10; // x25
  void *i; // x26
  void *v12; // x23
  void *v13; // x24
  void *v14; // x23
  GCDAsyncUdpSocket *v15; // x22
  GCDAsyncUdpSocket *v16; // x22
  GCDAsyncUdpSocket *v17; // x22
  __int128 v18; // [xsp+0h] [xbp-120h] BYREF
  __int128 v19; // [xsp+10h] [xbp-110h]
  __int128 v20; // [xsp+20h] [xbp-100h]
  __int128 v21; // [xsp+30h] [xbp-F0h]
  _BYTE v22[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel pendingRequests](self, "pendingRequests"));
  v4 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v3, "allValues"));
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel pendingRequests](self, "pendingRequests"));
  -[NSMutableDictionary removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(
         -[DLWTunnelControlChannel errorWithCode:description:](
           self,
           "errorWithCode:description:",
           -3,
           CFSTR("Tunnel control channel stopped")));
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v21 = 0u;
  v7 = objc_retain(v4);
  v8 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v19;
    do
    {
      for ( i = 0; i != v9; i = (char *)i + 1 )
      {
        if ( *(_QWORD *)v19 != v10 )
          objc_enumerationMutation(v7);
        v12 = *(void **)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)i);
        v13 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "completion", (_QWORD)v18));
        v14 = objc_retainAutoreleasedReturnValue(objc_msgSend(v12, "callbackQueue"));
        -[DLWTunnelControlChannel invokeCompletion:queue:payload:error:](
          self,
          "invokeCompletion:queue:payload:error:",
          v13,
          v14,
          0,
          v6);
        objc_release(v14);
        objc_release(v13);
      }
      v9 = objc_msgSend(v7, "countByEnumeratingWithState:objects:count:", &v18, v22, 16);
    }
    while ( v9 );
  }
  objc_release(v7);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel socket](self, "socket"));
  objc_release(v15);
  if ( v15 )
  {
    v16 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel socket](self, "socket"));
    -[GCDAsyncUdpSocket setDelegate:](v16, "setDelegate:", 0);
    objc_release(v16);
    v17 = objc_retainAutoreleasedReturnValue(-[DLWTunnelControlChannel socket](self, "socket"));
    -[GCDAsyncUdpSocket close](v17, "close");
    objc_release(v17);
    -[DLWTunnelControlChannel setSocket:](self, "setSocket:", 0);
  }
  objc_release(v6);
  objc_release(v7);
}