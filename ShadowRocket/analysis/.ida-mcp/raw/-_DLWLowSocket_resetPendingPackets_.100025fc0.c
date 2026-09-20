// -[DLWLowSocket resetPendingPackets] @ 0x100025fc0 size=0x1fc
void __cdecl -[DLWLowSocket resetPendingPackets](DLWLowSocket *self, SEL a2)
{
  NSMutableArray *v3; // x20
  void *v4; // x21
  NSMutableArray *v5; // x20
  void *v6; // x21
  NSMutableArray *v7; // x20
  id v8; // x20
  void *v9; // x0
  void *v10; // x21
  __int64 v11; // x23
  void *i; // x26
  void *v13; // x22
  __int64 v14; // x0
  __int64 v15; // x0
  id v16; // x22
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+48h] [xbp-D8h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
  v4 = -[NSMutableArray count](v3, "count");
  objc_release(v3);
  if ( v4 )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
    v6 = -[NSMutableArray copy](v5, "copy");
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket pendings](self, "pendings"));
    -[NSMutableArray removeAllObjects](v7, "removeAllObjects");
    objc_release(v7);
    v19 = 0u;
    v20 = 0u;
    v17 = 0u;
    v18 = 0u;
    v8 = objc_retain(v6);
    v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
    if ( v9 )
    {
      v10 = v9;
      v11 = *(_QWORD *)v18;
      do
      {
        for ( i = 0; i != v10; i = (char *)i + 1 )
        {
          if ( *(_QWORD *)v18 != v11 )
            objc_enumerationMutation(v8);
          v13 = *(void **)(*((_QWORD *)&v17 + 1) + 8LL * (_QWORD)i);
          v14 = objc_opt_class(&OBJC_CLASS___DLWDNSQuery);
          if ( (objc_opt_isKindOfClass(v13, v14) & 1) != 0 )
          {
            objc_msgSend(v13, "cancel");
          }
          else
          {
            v15 = objc_opt_class(&OBJC_CLASS___NSData);
            if ( (objc_opt_isKindOfClass(v13, v15) & 1) != 0 )
            {
              v16 = objc_retain(v13);
              if ( objc_msgSend(v16, "length", (_QWORD)v17) )
              {
                if ( (*(_BYTE *)objc_msgSend(objc_retainAutorelease(v16), "bytes") & 0xF0) == 0x60 )
                  -[DLWLowSocket resetLocalPacket6:](self, "resetLocalPacket6:", v16);
                else
                  -[DLWLowSocket resetLocalPacket:](self, "resetLocalPacket:", v16);
              }
              objc_release(v16);
            }
          }
        }
        v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v17, v21, 16);
      }
      while ( v10 );
    }
    objc_release(v8);
    objc_release(v8);
  }
}