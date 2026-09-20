// -[DLWQuicSocket notifyDidReceiveBytes:length:] @ 0x10003dcac
void __cdecl -[DLWQuicSocket notifyDidReceiveBytes:length:](
        DLWQuicSocket *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4)
{
  GCDAsyncReadPacket *currentRead; // x20
  void *v8; // x0
  id v9; // x21
  GCDAsyncReadPacket *v10; // x0
  void *v11; // x0
  size_t v12; // x20
  bool v13; // cc
  size_t v14; // x22
  GCDAsyncReadPacket *v15; // x8
  unsigned __int64 readLength; // x9
  GCDAsyncReadPacket *v17; // x8
  _BOOL4 v18; // w8
  unsigned int flags; // w9
  bool v20; // w20
  unsigned __int64 maxLength; // x9
  bool v22; // [xsp+Fh] [xbp-31h] BYREF

  v22 = 0;
  if ( !self->currentRead || (self->flags & 8) != 0 )
  {
    -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", a4);
    memcpy(-[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"), a3, a4);
    -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", a4);
    -[DLWQuicSocket suspendReadSource](self, "suspendReadSource");
LABEL_7:
    v9 = 0;
    goto LABEL_8;
  }
  if ( -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
  {
    -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", a4);
    memcpy(-[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"), a3, a4);
    -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", a4);
    currentRead = self->currentRead;
    if ( currentRead->term )
      v8 = -[GCDAsyncReadPacket readLengthForTermWithPreBuffer:found:](
             self->currentRead,
             "readLengthForTermWithPreBuffer:found:",
             self->preBuffer,
             &v22);
    else
      v8 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](
             currentRead,
             "readLengthForNonTermWithHint:",
             -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes"));
    v12 = (size_t)v8;
    -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
      self->currentRead,
      "ensureCapacityForAdditionalDataOfLength:",
      v8);
    memcpy(
      (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
    + self->currentRead->startOffset
    + self->currentRead->bytesDone,
      -[GCDAsyncSocketPreBuffer readBuffer](self->preBuffer, "readBuffer"),
      v12);
    -[GCDAsyncSocketPreBuffer didRead:](self->preBuffer, "didRead:", v12);
  }
  else
  {
    v10 = self->currentRead;
    if ( v10->term )
      v11 = -[GCDAsyncReadPacket readLengthForTermWithReadBuffer:availableBytes:found:](
              v10,
              "readLengthForTermWithReadBuffer:availableBytes:found:",
              a3,
              a4,
              &v22);
    else
      v11 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](v10, "readLengthForNonTermWithHint:", a4);
    v12 = (size_t)v11;
    -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](
      self->currentRead,
      "ensureCapacityForAdditionalDataOfLength:",
      v11);
    memcpy(
      (char *)-[NSMutableData mutableBytes](self->currentRead->buffer, "mutableBytes")
    + self->currentRead->startOffset
    + self->currentRead->bytesDone,
      a3,
      v12);
    v13 = a4 > v12;
    v14 = a4 - v12;
    if ( v13 )
    {
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](self->preBuffer, "ensureCapacityForWrite:", v14);
      memcpy(-[GCDAsyncSocketPreBuffer writeBuffer](self->preBuffer, "writeBuffer"), &a3[v12], v14);
      -[GCDAsyncSocketPreBuffer didWrite:](self->preBuffer, "didWrite:", v14);
    }
  }
  self->currentRead->bytesDone += v12;
  v15 = self->currentRead;
  readLength = v15->readLength;
  if ( !readLength )
  {
    if ( v15->term )
    {
      if ( v22 )
      {
        v9 = 0;
      }
      else
      {
        maxLength = v15->maxLength;
        if ( !maxLength || v15->bytesDone < maxLength )
        {
          v9 = 0;
          goto LABEL_19;
        }
        v9 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket readMaxedOutError](self, "readMaxedOutError"));
        if ( !v22 )
          goto LABEL_19;
      }
LABEL_30:
      v20 = (self->flags & 0x4000) == 0;
LABEL_32:
      -[DLWQuicSocket completeCurrentRead](self, "completeCurrentRead");
      if ( v9 )
        goto LABEL_8;
      if ( v20 || -[GCDAsyncSocketPreBuffer availableBytes](self->preBuffer, "availableBytes") )
        -[DLWQuicSocket maybeDequeueRead](self, "maybeDequeueRead");
      goto LABEL_7;
    }
    readLength = v15->maxLength;
    if ( !readLength )
    {
      v9 = 0;
      v22 = 0;
      goto LABEL_19;
    }
  }
  v9 = 0;
  v22 = v15->bytesDone == readLength;
  if ( v22 )
    goto LABEL_30;
LABEL_19:
  v17 = self->currentRead;
  if ( v17->readLength || v17->term )
  {
    v18 = 0;
  }
  else
  {
    v18 = v12 != 0;
    v22 = v12 != 0;
  }
  flags = self->flags;
  v20 = (flags & 0x4000) == 0;
  if ( v18 || v9 )
  {
    if ( !v18 )
      goto LABEL_8;
    goto LABEL_32;
  }
  if ( (flags & 0x4000) == 0 && !self->socketFDBytesAvailable )
  {
    -[DLWQuicSocket resumeReadSource](self, "resumeReadSource");
    goto LABEL_7;
  }
LABEL_8:
  objc_release(v9);
}
