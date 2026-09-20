// -[DLWAnyTLSSession doWriteData] @ 0x10004959c size=0x2d4
void __cdecl -[DLWAnyTLSSession doWriteData](DLWAnyTLSSession *self, SEL a2)
{
  unsigned int flags; // w8
  DLWAnyTLSWritePacket *currentWrite; // x0
  __int64 streamId; // x20
  char *v6; // x21
  unsigned int v7; // w8
  NSMutableData *v8; // x21
  unsigned int v9; // w23
  __int64 v10; // x3
  DLWAnyTLSSession *v11; // x0
  NSMutableData *v12; // x2
  DLWAnyTLSPadding *v13; // x23
  NSString *v14; // x22
  DLWAnyTLSWritePacket *v15; // x0
  __int16 v16; // [xsp+6h] [xbp-4Ah] BYREF
  unsigned int v17; // [xsp+8h] [xbp-48h] BYREF
  char v18; // [xsp+Fh] [xbp-41h] BYREF

  if ( self->currentWrite )
  {
    flags = self->flags;
    if ( (flags & 0x10) != 0 )
    {
      self->flags = flags & 0xFFFFFFEF;
      currentWrite = self->currentWrite;
      streamId = currentWrite->streamId;
      if ( currentWrite->buffer )
      {
        v6 = -[NSData length](currentWrite->buffer, "length");
        v7 = self->flags;
        if ( (v7 & 4) != 0 )
        {
          self->flags = v7 & 0xFFFFFFDB | 0x20;
          v13 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSSession padding](self, "padding"));
          v14 = objc_retainAutoreleasedReturnValue(-[DLWAnyTLSPadding settings](v13, "settings"));
          objc_release(v13);
          v8 = objc_retainAutoreleasedReturnValue(
                 +[NSMutableData dataWithCapacity:](
                   &OBJC_CLASS___NSMutableData,
                   "dataWithCapacity:",
                   (char *)-[NSString length](v14, "length") + (_QWORD)v6 + 21));
          v18 = 4;
          -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v18, 1);
          v17 = 0;
          -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v17, 4);
          v16 = bswap32((unsigned int)-[NSString length](v14, "length")) >> 16;
          -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v16, 2);
          -[NSMutableData appendBytes:length:](
            v8,
            "appendBytes:length:",
            -[NSString UTF8String](objc_retainAutorelease(v14), "UTF8String"),
            -[NSString length](v14, "length"));
          v18 = 1;
          -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v18, 1);
          v9 = bswap32(streamId);
          v17 = v9;
          -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v17, 4);
          v16 = 0;
          -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v16, 2);
          objc_release(v14);
        }
        else
        {
          v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", v6 + 7));
          v9 = bswap32(streamId);
        }
        v18 = 2;
        -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v18, 1);
        v17 = v9;
        -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v17, 4);
        v16 = bswap32((unsigned int)-[NSData length](self->currentWrite->buffer, "length")) >> 16;
        -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v16, 2);
        -[NSMutableData appendData:](v8, "appendData:", self->currentWrite->buffer);
        v15 = self->currentWrite;
        self->currentWrite = 0;
        objc_release(v15);
        v11 = self;
        v12 = v8;
        v10 = streamId;
      }
      else
      {
        self->currentWrite = 0;
        objc_release(currentWrite);
        v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 7));
        v18 = 3;
        -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v18, 1);
        v17 = bswap32(streamId);
        -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v17, 4);
        v16 = 0;
        -[NSMutableData appendBytes:length:](v8, "appendBytes:length:", &v16, 2);
        self->flags |= 0x200u;
        v10 = -streamId;
        v11 = self;
        v12 = v8;
      }
      -[DLWAnyTLSSession writeFrame:tag:](v11, "writeFrame:tag:", v12, v10);
      objc_release(v8);
    }
  }
}