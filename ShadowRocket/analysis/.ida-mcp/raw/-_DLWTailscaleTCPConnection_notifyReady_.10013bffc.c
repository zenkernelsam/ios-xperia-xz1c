// -[DLWTailscaleTCPConnection notifyReady] @ 0x10013bffc
void __cdecl -[DLWTailscaleTCPConnection notifyReady](DLWTailscaleTCPConnection *self, SEL a2)
{
  DLWTailscaleTCPConnectionDelegate *v3; // x20
  char v4; // w21
  DLWTailscaleTCPConnectionDelegate *v5; // x20
  NSMutableArray *v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x24
  void *v10; // x25
  __int64 v11; // x22
  DLWChainSocket *v12; // x23
  NSMutableArray *v13; // x20
  DLWChainSocket *v14; // x19
  __int128 v15; // [xsp+0h] [xbp-110h] BYREF
  __int128 v16; // [xsp+10h] [xbp-100h]
  __int128 v17; // [xsp+20h] [xbp-F0h]
  __int128 v18; // [xsp+30h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-C8h] BYREF

  if ( !-[DLWTailscaleTCPConnection ready](self, "ready") )
  {
    -[DLWTailscaleTCPConnection setReady:](self, "setReady:", 1);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection delegate](self, "delegate"));
    v4 = objc_opt_respondsToSelector(v3, "tailscaleTCPConnectionDidReady:");
    objc_release(v3);
    if ( (v4 & 1) != 0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection delegate](self, "delegate"));
      -[DLWTailscaleTCPConnectionDelegate tailscaleTCPConnectionDidReady:](v5, "tailscaleTCPConnectionDidReady:", self);
      objc_release(v5);
    }
    v17 = 0u;
    v18 = 0u;
    v15 = 0u;
    v16 = 0u;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection pendingWrites](self, "pendingWrites", 0));
    v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
           v6,
           "countByEnumeratingWithState:objects:count:",
           &v15,
           v19,
           16);
    if ( v7 )
    {
      v8 = v7;
      v9 = *(_QWORD *)v16;
      do
      {
        v10 = 0;
        do
        {
          if ( *(_QWORD *)v16 != v9 )
            objc_enumerationMutation(v6);
          v11 = *(_QWORD *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)v10);
          v12 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
          -[DLWChainSocket writeData:withTimeout:tag:](v12, "writeData:withTimeout:tag:", v11, 0, -1.0);
          objc_release(v12);
          v10 = (char *)v10 + 1;
        }
        while ( v8 != v10 );
        v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v6,
               "countByEnumeratingWithState:objects:count:",
               &v15,
               v19,
               16);
      }
      while ( v8 );
    }
    objc_release(v6);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection pendingWrites](self, "pendingWrites"));
    -[NSMutableArray removeAllObjects](v13, "removeAllObjects");
    objc_release(v13);
    v14 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
    -[DLWChainSocket readDataWithTimeout:tag:](v14, "readDataWithTimeout:tag:", 0, -1.0);
    objc_release(v14);
  }
}
