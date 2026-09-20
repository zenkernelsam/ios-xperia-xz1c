// -[DLWTailscaleSocket sendPendingPackets] @ 0x100137240
void __cdecl -[DLWTailscaleSocket sendPendingPackets](DLWTailscaleSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21
  NSMutableArray *v5; // x20
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x23
  void *v10; // x27
  void *v11; // x22
  __int64 v12; // x0
  __int64 v13; // x0
  __int64 v14; // x0
  id v15; // x0
  void *v16; // x22
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
  v4 = -[NSMutableArray copy](v3, "copy");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
  -[NSMutableArray removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  self->_hasPendingTailnetDNS = 0;
  self->_hasPendingRawPackets = 0;
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v18;
    do
    {
      v10 = 0;
      do
      {
        if ( *(_QWORD *)v18 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)v10);
        v12 = objc_opt_class(&OBJC_CLASS___DLWDNSQuery);
        if ( (objc_opt_isKindOfClass(v11, v12) & 1) != 0 )
        {
          -[DLWTailscaleSocket sendDNSQuery:](self, "sendDNSQuery:", v11);
        }
        else
        {
          v13 = objc_opt_class(&OBJC_CLASS___NSData);
          if ( (objc_opt_isKindOfClass(v11, v13) & 1) != 0 )
          {
            v14 = objc_opt_class(&OBJC_CLASS___NSMutableData);
            if ( (objc_opt_isKindOfClass(v11, v14) & 1) != 0 )
              v15 = objc_retain(v11);
            else
              v15 = objc_msgSend(v11, "mutableCopy", (_QWORD)v17);
            v16 = v15;
            -[DLWLowSocket forwardRawPacket:](self, "forwardRawPacket:", v15, (_QWORD)v17);
            objc_release(v16);
          }
        }
        v10 = (char *)v10 + 1;
      }
      while ( v8 != v10 );
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  objc_release(v6);
}
