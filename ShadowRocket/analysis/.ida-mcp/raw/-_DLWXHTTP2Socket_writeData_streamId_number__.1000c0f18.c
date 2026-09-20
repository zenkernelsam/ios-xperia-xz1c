// -[DLWXHTTP2Socket writeData:streamId:number:] @ 0x1000c0f18
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWXHTTP2Socket writeData:streamId:number:](
        DLWXHTTP2Socket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5)
{
  __int64 v5; // x20
  id v7; // x19
  DLWXHTTPConfig *v8; // x22
  unsigned int v9; // w23
  id v10; // x22
  void *v11; // x0
  void *v12; // x23
  __int64 v13; // x24
  void *v14; // x25
  __int128 v15; // [xsp+0h] [xbp-110h] BYREF
  __int128 v16; // [xsp+10h] [xbp-100h]
  __int128 v17; // [xsp+20h] [xbp-F0h]
  __int128 v18; // [xsp+30h] [xbp-E0h]
  _BYTE v19[128]; // [xsp+48h] [xbp-C8h] BYREF

  v5 = *(_QWORD *)&a4;
  v7 = objc_retain(a3);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket config](self, "config"));
  v9 = -[DLWXHTTPConfig isPacketUp](v8, "isPacketUp");
  objc_release(v8);
  if ( v9 )
  {
    v17 = 0u;
    v18 = 0u;
    v15 = 0u;
    v16 = 0u;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket packetBodiesForData:](self, "packetBodiesForData:", v7, 0));
    v11 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
    if ( v11 )
    {
      v12 = v11;
      v13 = *(_QWORD *)v16;
      do
      {
        v14 = 0;
        do
        {
          if ( *(_QWORD *)v16 != v13 )
            objc_enumerationMutation(v10);
          -[DLWXHTTP2Socket submitPacket:withStreamId:](
            self,
            "submitPacket:withStreamId:",
            *(_QWORD *)(*((_QWORD *)&v15 + 1) + 8LL * (_QWORD)v14),
            v5);
          v14 = (char *)v14 + 1;
        }
        while ( v12 != v14 );
        v12 = objc_msgSend(v10, "countByEnumeratingWithState:objects:count:", &v15, v19, 16);
      }
      while ( v12 );
    }
    objc_release(v10);
  }
  else
  {
    -[DLWXHTTP2Socket submitPayload:withStreamId:](self, "submitPayload:withStreamId:", v7, v5);
  }
  objc_release(v7);
}
