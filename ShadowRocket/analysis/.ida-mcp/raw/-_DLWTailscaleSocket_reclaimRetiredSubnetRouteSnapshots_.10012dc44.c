// -[DLWTailscaleSocket reclaimRetiredSubnetRouteSnapshots] @ 0x10012dc44
void __cdecl -[DLWTailscaleSocket reclaimRetiredSubnetRouteSnapshots](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableArray *v4; // x20
  void *v5; // x0
  void *v6; // x21
  __int64 v7; // x23
  void *v8; // x24
  __int128 v9; // [xsp+0h] [xbp-110h] BYREF
  __int128 v10; // [xsp+10h] [xbp-100h]
  __int128 v11; // [xsp+20h] [xbp-F0h]
  __int128 v12; // [xsp+30h] [xbp-E0h]
  _BYTE v13[128]; // [xsp+48h] [xbp-C8h] BYREF

  if ( -[NSMutableArray count](self->_retiredSubnetRouteSnapshots, "count") )
  {
    if ( !atomic_load(&self->_subnetRouteSnapshotReaders) )
    {
      v11 = 0u;
      v12 = 0u;
      v9 = 0u;
      v10 = 0u;
      v4 = objc_retain(self->_retiredSubnetRouteSnapshots);
      v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v4,
             "countByEnumeratingWithState:objects:count:",
             &v9,
             v13,
             16);
      if ( v5 )
      {
        v6 = v5;
        v7 = *(_QWORD *)v10;
        do
        {
          v8 = 0;
          do
          {
            if ( *(_QWORD *)v10 != v7 )
              objc_enumerationMutation(v4);
            free(objc_msgSend(*(id *)(*((_QWORD *)&v9 + 1) + 8LL * (_QWORD)v8), "pointerValue", (_QWORD)v9));
            v8 = (char *)v8 + 1;
          }
          while ( v6 != v8 );
          v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
                 v4,
                 "countByEnumeratingWithState:objects:count:",
                 &v9,
                 v13,
                 16);
        }
        while ( v6 );
      }
      objc_release(v4);
      -[NSMutableArray removeAllObjects](self->_retiredSubnetRouteSnapshots, "removeAllObjects");
    }
  }
}
