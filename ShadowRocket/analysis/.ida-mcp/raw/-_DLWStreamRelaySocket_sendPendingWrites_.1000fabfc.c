// -[DLWStreamRelaySocket sendPendingWrites] @ 0x1000fabfc
void __cdecl -[DLWStreamRelaySocket sendPendingWrites](DLWStreamRelaySocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x0
  void *v5; // x21
  __int64 v6; // x22
  void *v7; // x23
  NSMutableArray *v8; // x19
  __int128 v9; // [xsp+0h] [xbp-100h] BYREF
  __int128 v10; // [xsp+10h] [xbp-F0h]
  __int128 v11; // [xsp+20h] [xbp-E0h]
  __int128 v12; // [xsp+30h] [xbp-D0h]
  _BYTE v13[128]; // [xsp+48h] [xbp-B8h] BYREF

  v9 = 0u;
  v10 = 0u;
  v11 = 0u;
  v12 = 0u;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket pendingWrites](self, "pendingWrites", 0));
  v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v3,
         "countByEnumeratingWithState:objects:count:",
         &v9,
         v13,
         16);
  if ( v4 )
  {
    v5 = v4;
    v6 = *(_QWORD *)v10;
    do
    {
      v7 = 0;
      do
      {
        if ( *(_QWORD *)v10 != v6 )
          objc_enumerationMutation(v3);
        -[DLWStreamRelaySocket writeStreamData:](
          self,
          "writeStreamData:",
          *(_QWORD *)(*((_QWORD *)&v9 + 1) + 8LL * (_QWORD)v7));
        v7 = (char *)v7 + 1;
      }
      while ( v5 != v7 );
      v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v3,
             "countByEnumeratingWithState:objects:count:",
             &v9,
             v13,
             16);
    }
    while ( v5 );
  }
  objc_release(v3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket pendingWrites](self, "pendingWrites"));
  -[NSMutableArray removeAllObjects](v8, "removeAllObjects");
  objc_release(v8);
}
