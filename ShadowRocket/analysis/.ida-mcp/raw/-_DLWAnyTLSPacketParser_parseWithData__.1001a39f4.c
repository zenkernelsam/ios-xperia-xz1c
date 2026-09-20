// -[DLWAnyTLSPacketParser parseWithData:] @ 0x1001a39f4
void __cdecl -[DLWAnyTLSPacketParser parseWithData:](DLWAnyTLSPacketParser *self, SEL a2, id a3)
{
  id v4; // x20
  char *v5; // x21
  unsigned __int8 *v6; // x0
  unsigned __int8 *v7; // x22
  int state; // w9
  __int64 v9; // x8
  __int64 chunkLength; // x9
  __int64 chunkLocation; // x9
  size_t v12; // x23
  unsigned __int16 v13; // w8
  NSData *v14; // x23

  v4 = objc_retain(a3);
  v5 = (char *)objc_msgSend(v4, "length");
  v6 = (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v4), "bytes");
  if ( v5 )
  {
    v7 = v6;
    do
    {
      state = self->state;
      if ( state == 2 )
      {
        chunkLocation = self->chunkLocation;
        if ( (unsigned __int64)self->chunkLength - chunkLocation >= (unsigned __int64)v5 )
          v12 = (size_t)v5;
        else
          v12 = self->chunkLength - chunkLocation;
        memcpy(&self->payload[chunkLocation], v7, v12);
        v5 -= v12;
        v7 += v12;
        v13 = self->chunkLocation + v12;
        self->chunkLocation = v13;
        if ( self->chunkLength == v13 )
        {
          v14 = objc_retainAutoreleasedReturnValue(
                  +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
                    &OBJC_CLASS___NSData,
                    "dataWithBytesNoCopy:length:freeWhenDone:",
                    self->payload,
                    v13,
                    1));
          -[NSMutableArray addObject:](self->packets, "addObject:", v14);
          self->state = 0;
          self->payload = 0;
          *(_DWORD *)&self->chunkLocation = 0;
          objc_release(v14);
        }
      }
      else
      {
        v9 = *v7;
        if ( state == 1 )
        {
          chunkLength = self->chunkLength;
          self->chunkLength = chunkLength | v9;
          self->state = 2;
          --v5;
          ++v7;
          self->payload = (char *)malloc(chunkLength | v9);
        }
        else if ( !self->state )
        {
          self->chunkLength = (_WORD)v9 << 8;
          self->state = 1;
          --v5;
          ++v7;
        }
      }
    }
    while ( v5 );
  }
  objc_release(v4);
}
