// -[DLWXHTTP3Socket writeData:streamId:number:] @ 0x1001c7c94
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP3Socket writeData:streamId:number:](
        DLWXHTTP3Socket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5)
{
  __int64 v6; // x22
  id v8; // x20
  void *v9; // x0
  void *v10; // x23
  __int64 v11; // x25
  void *v12; // x28
  DLWXHTTPWritePacket *v13; // x24
  __int128 v14; // [xsp+0h] [xbp-120h] BYREF
  __int128 v15; // [xsp+10h] [xbp-110h]
  __int128 v16; // [xsp+20h] [xbp-100h]
  __int128 v17; // [xsp+30h] [xbp-F0h]
  _BYTE v18[128]; // [xsp+40h] [xbp-E0h] BYREF

  v6 = *(_QWORD *)&a4;
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket packetBodiesForData:](self, "packetBodiesForData:", a3));
  v14 = 0u;
  v15 = 0u;
  v16 = 0u;
  v17 = 0u;
  v9 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
  if ( v9 )
  {
    v10 = v9;
    v11 = *(_QWORD *)v15;
    do
    {
      v12 = 0;
      do
      {
        if ( *(_QWORD *)v15 != v11 )
          objc_enumerationMutation(v8);
        v13 = -[DLWXHTTPWritePacket initWithData:streamId:number:](
                objc_alloc(&OBJC_CLASS___DLWXHTTPWritePacket),
                "initWithData:streamId:number:",
                *(_QWORD *)(*((_QWORD *)&v14 + 1) + 8LL * (_QWORD)v12),
                v6,
                a5);
        -[NSMutableArray addObject:](self->writeQueue, "addObject:", v13);
        objc_release(v13);
        v12 = (char *)v12 + 1;
      }
      while ( v10 != v12 );
      v10 = objc_msgSend(v8, "countByEnumeratingWithState:objects:count:", &v14, v18, 16);
    }
    while ( v10 );
  }
  if ( (self->flags & 0x80) == 0 )
    -[DLWXHTTP3Socket maybeDequeueWrite](self, "maybeDequeueWrite");
  objc_release(v8);
}
