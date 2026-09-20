// -[DLWLowSocket sendPendingPackets] @ 0x100025e4c size=0x174
void __cdecl -[DLWLowSocket sendPendingPackets](DLWLowSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21
  NSMutableArray *v5; // x20
  id v6; // x20
  void *v7; // x0
  void *v8; // x21
  __int64 v9; // x23
  void *v10; // x25
  __int64 v11; // x22
  __int64 v12; // x0
  __int128 v13; // [xsp+0h] [xbp-110h] BYREF
  __int128 v14; // [xsp+10h] [xbp-100h]
  __int128 v15; // [xsp+20h] [xbp-F0h]
  __int128 v16; // [xsp+30h] [xbp-E0h]
  _BYTE v17[128]; // [xsp+48h] [xbp-C8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
  v4 = -[NSMutableArray copy](v3, "copy");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
  -[NSMutableArray removeAllObjects](v5, "removeAllObjects");
  objc_release(v5);
  v15 = 0u;
  v16 = 0u;
  v13 = 0u;
  v14 = 0u;
  v6 = objc_retain(v4);
  v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
  if ( v7 )
  {
    v8 = v7;
    v9 = *(_QWORD *)v14;
    do
    {
      v10 = 0;
      do
      {
        if ( *(_QWORD *)v14 != v9 )
          objc_enumerationMutation(v6);
        v11 = *(_QWORD *)(*((_QWORD *)&v13 + 1) + 8LL * (_QWORD)v10);
        v12 = objc_opt_class(&OBJC_CLASS___DLWDNSQuery);
        if ( (objc_opt_isKindOfClass(v11, v12) & 1) != 0 )
          -[DLWLowSocket sendDNSQuery:](self, "sendDNSQuery:", v11);
        else
          -[DLWLowSocket sendRawPacket:](self, "sendRawPacket:", v11, (_QWORD)v13);
        v10 = (char *)v10 + 1;
      }
      while ( v8 != v10 );
      v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v13, v17, 16);
    }
    while ( v8 );
  }
  objc_release(v6);
  objc_release(v6);
}