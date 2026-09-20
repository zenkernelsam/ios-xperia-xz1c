// -[DLWTailscaleSocket releaseOnDemandRequests] @ 0x100136e24
void __cdecl -[DLWTailscaleSocket releaseOnDemandRequests](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  NSMutableArray *onDemandRequests; // x0
  NSMutableArray *v5; // x20
  void *v6; // x0
  void *v7; // x21
  __int64 v8; // x24
  void *v9; // x26
  __int64 v10; // x22
  __int64 v11; // x0
  NSMutableArray *v12; // x23
  __int64 v13; // x0
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+40h] [xbp-E0h] BYREF

  v3 = objc_retain(self->_onDemandRequests);
  onDemandRequests = self->_onDemandRequests;
  self->_onDemandRequests = 0;
  objc_release(onDemandRequests);
  ++self->_onDemandRequestGeneration;
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v5 = objc_retain(v3);
  v6 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v5,
         "countByEnumeratingWithState:objects:count:",
         &v14,
         v18,
         16);
  if ( v6 )
  {
    v7 = v6;
    v8 = *(_QWORD *)v15;
    do
    {
      v9 = 0;
      do
      {
        if ( *(_QWORD *)v15 != v8 )
          objc_enumerationMutation(v5);
        v10 = *(_QWORD *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v9);
        v11 = objc_opt_class(&OBJC_CLASS___DLWDNSQuery);
        if ( (objc_opt_isKindOfClass(v10, v11) & 1) != 0 )
        {
          self->_hasPendingTailnetDNS = 1;
          v12 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
          -[NSMutableArray addObject:](v12, "addObject:", v10);
          objc_release(v12);
        }
        else
        {
          v13 = objc_opt_class(&OBJC_CLASS___NSData);
          if ( (objc_opt_isKindOfClass(v10, v13) & 1) != 0 )
            -[DLWTailscaleSocket appendPendingRawPacket:](self, "appendPendingRawPacket:", v10, (_QWORD)v14);
        }
        v9 = (char *)v9 + 1;
      }
      while ( v7 != v9 );
      v7 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
             v5,
             "countByEnumeratingWithState:objects:count:",
             &v14,
             v18,
             16);
    }
    while ( v7 );
  }
  objc_release(v5);
  objc_release(v5);
}
