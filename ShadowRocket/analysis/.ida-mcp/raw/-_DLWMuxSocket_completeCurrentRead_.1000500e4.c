// -[DLWMuxSocket completeCurrentRead] @ 0x1000500e4
void __cdecl -[DLWMuxSocket completeCurrentRead](DLWMuxSocket *self, SEL a2)
{
  GCDAsyncReadPacket *currentRead; // x8
  NSMutableData *buffer; // x0
  NSMutableData *v5; // x0
  NSUInteger v6; // x0
  GCDAsyncReadPacket *v7; // x8
  unsigned __int64 originalBufferLength; // x9
  unsigned __int64 bytesDone; // x11
  unsigned __int64 v10; // x2
  NSMutableData *v11; // x20
  id WeakRetained; // x21
  GCDAsyncReadPacket *v13; // x22
  NSObject *delegateQueue; // x23
  GCDAsyncReadPacket *v15; // x22
  void **v16; // [xsp+0h] [xbp-70h] BYREF
  __int64 v17; // [xsp+8h] [xbp-68h]
  __int64 (__fastcall *v18)(); // [xsp+10h] [xbp-60h]
  void *v19; // [xsp+18h] [xbp-58h]
  id v20; // [xsp+20h] [xbp-50h]
  DLWMuxSocket *v21; // [xsp+28h] [xbp-48h]
  id v22; // [xsp+30h] [xbp-40h]
  id v23; // [xsp+38h] [xbp-38h]

  currentRead = self->currentRead;
  buffer = currentRead->buffer;
  if ( currentRead->bufferOwner )
  {
    -[NSMutableData setLength:](buffer, "setLength:", currentRead->bytesDone);
    v5 = objc_retain(self->currentRead->buffer);
  }
  else
  {
    v6 = -[NSMutableData length](buffer, "length");
    v7 = self->currentRead;
    originalBufferLength = v7->originalBufferLength;
    if ( v6 > originalBufferLength )
    {
      bytesDone = v7->bytesDone;
      if ( bytesDone + v7->startOffset <= originalBufferLength )
        v10 = v7->originalBufferLength;
      else
        v10 = bytesDone + v7->startOffset;
      -[NSMutableData setLength:](v7->buffer, "setLength:", v10);
      v7 = self->currentRead;
    }
    v5 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             (char *)-[NSMutableData mutableBytes](v7->buffer, "mutableBytes") + self->currentRead->startOffset,
             self->currentRead->bytesDone,
             0));
  }
  v11 = v5;
  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  if ( self->delegateQueue && (*(_BYTE *)&self->delegateFlags & 2) != 0 )
  {
    v13 = objc_retain(self->currentRead);
    delegateQueue = (NSObject *)self->delegateQueue;
    v16 = _NSConcreteStackBlock;
    v17 = 3254779904LL;
    v18 = sub_1000502E0;
    v19 = &unk_1007188C0;
    v20 = objc_retain(WeakRetained);
    v21 = self;
    v22 = objc_retain(v11);
    v23 = v13;
    v15 = objc_retain(v13);
    dispatch_async(delegateQueue, &v16);
    objc_release(v23);
    objc_release(v22);
    objc_release(v20);
    objc_release(v15);
  }
  self->bytesToAck += -[NSMutableData length](v11, "length", v16, v17, v18, v19);
  -[DLWMuxSocket endCurrentRead](self, "endCurrentRead");
  objc_release(WeakRetained);
  objc_release(v11);
}
