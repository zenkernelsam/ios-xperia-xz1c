// -[DLWHTTP3WritePacket initWithBuffers:streamId:frameId:] @ 0x100054e54
DLWHTTP3WritePacket *__cdecl -[DLWHTTP3WritePacket initWithBuffers:streamId:frameId:](
        DLWHTTP3WritePacket *self,
        SEL a2,
        id a3,
        unsigned int a4,
        signed __int64 a5)
{
  id v9; // x21
  DLWHTTP3WritePacket *v10; // x0
  DLWHTTP3WritePacket *v11; // x22
  id v12; // x23
  void *v13; // x0
  void *v14; // x24
  __int64 v15; // x25
  void *v16; // x26
  __int128 v18; // [xsp+0h] [xbp-130h] BYREF
  __int128 v19; // [xsp+10h] [xbp-120h]
  __int128 v20; // [xsp+20h] [xbp-110h]
  __int128 v21; // [xsp+30h] [xbp-100h]
  objc_super v22; // [xsp+48h] [xbp-E8h] BYREF
  _BYTE v23[128]; // [xsp+58h] [xbp-D8h] BYREF

  v9 = objc_retain(a3);
  v22.receiver = self;
  v22.super_class = (Class)&OBJC_CLASS___DLWHTTP3WritePacket;
  v10 = -[DLWHTTP3WritePacket init](&v22, "init");
  v11 = v10;
  if ( v10 )
  {
    objc_storeStrong((id *)&v10->buffers, a3);
    v11->totalLength = 0;
    v20 = 0u;
    v21 = 0u;
    v18 = 0u;
    v19 = 0u;
    v12 = objc_retain(v9);
    v13 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v18, v23, 16);
    if ( v13 )
    {
      v14 = v13;
      v15 = *(_QWORD *)v19;
      do
      {
        v16 = 0;
        do
        {
          if ( *(_QWORD *)v19 != v15 )
            objc_enumerationMutation(v12);
          v11->totalLength += (unsigned __int64)objc_msgSend(
                                                  *(id *)(*((_QWORD *)&v18 + 1) + 8LL * (_QWORD)v16),
                                                  "length",
                                                  (_QWORD)v18);
          v16 = (char *)v16 + 1;
        }
        while ( v14 != v16 );
        v14 = objc_msgSend(v12, "countByEnumeratingWithState:objects:count:", &v18, v23, 16);
      }
      while ( v14 );
    }
    objc_release(v12);
    v11->bytesDone = 0;
    v11->streamId = a4;
    v11->frameId = a5;
  }
  objc_release(v9);
  return v11;
}
