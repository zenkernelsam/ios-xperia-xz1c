// -[DLWQuicSocket doReadFromPreBufferWithError:] @ 0x100043ecc
bool __cdecl -[DLWQuicSocket doReadFromPreBufferWithError:](DLWQuicSocket *self, SEL a2, id *a3)
{
  GCDAsyncReadPacket *currentRead; // x21
  void *v6; // x0
  size_t v7; // x21
  GCDAsyncReadPacket *v8; // x8
  unsigned __int64 readLength; // x9
  GCDAsyncReadPacket *v10; // x8
  bool v12; // zf
  unsigned __int64 maxLength; // x9
  char v14; // [xsp+Fh] [xbp-41h] BYREF

  v14 = 0;
  currentRead = self->currentRead;
  if ( currentRead->term )
    v6 = -[GCDAsyncReadPacket readLengthForTermWithPreBuffer:found:](
           self->currentRead,
           "readLengthForTermWithPreBuffer:found:",
           self->preBuffer,
           &v14);
  else
    v6 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](
           currentRead,
           "readLengthForNonTermWithHint:",
           -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes"));
  v7 = (size_t)v6;
  -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
    self->currentRead,
    "ensureCapacityForAdditionalDataOfLength:",
    v6);
  memcpy(
    (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
  + self->currentRead->startOffset
  + self->currentRead->bytesDone,
    -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
    v7);
  -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v7);
  self->currentRead->bytesDone += v7;
  v8 = self->currentRead;
  readLength = v8->readLength;
  if ( readLength )
  {
LABEL_5:
    if ( v8->bytesDone != readLength )
      goto LABEL_6;
    return 1;
  }
  if ( v8->term )
  {
    if ( (v14 & 1) != 0 )
      return 1;
    maxLength = v8->maxLength;
    if ( maxLength )
    {
      if ( v8->bytesDone >= maxLength )
      {
        *a3 = objc_autorelease(objc_retainAutoreleasedReturnValue(-[DLWQuicSocket readMaxedOutError](self, "readMaxedOutError")));
        if ( (v14 & 1) != 0 )
          return 1;
      }
    }
  }
  else
  {
    readLength = v8->maxLength;
    if ( readLength )
      goto LABEL_5;
  }
LABEL_6:
  v10 = self->currentRead;
  if ( v10->readLength )
    return 0;
  if ( v10->term )
    v12 = 1;
  else
    v12 = v7 == 0;
  return !v12;
}
