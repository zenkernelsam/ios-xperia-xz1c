// -[DLWQuicSocket completeCurrentRead] @ 0x1000444e8
void __cdecl -[DLWQuicSocket completeCurrentRead](DLWQuicSocket *self, SEL a2)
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
  id WeakRetained; // x0
  void *v13; // x21
  GCDAsyncReadPacket *v14; // x22
  NSObject *delegateQueue; // x23
  GCDAsyncReadPacket *v16; // x22
  void **v17; // [xsp+0h] [xbp-70h] BYREF
  __int64 v18; // [xsp+8h] [xbp-68h]
  __int64 (__fastcall *v19)(); // [xsp+10h] [xbp-60h]
  void *v20; // [xsp+18h] [xbp-58h]
  id v21; // [xsp+20h] [xbp-50h]
  DLWQuicSocket *v22; // [xsp+28h] [xbp-48h]
  id v23; // [xsp+30h] [xbp-40h]
  id v24; // [xsp+38h] [xbp-38h]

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
  v13 = WeakRetained;
  if ( self->delegateQueue && (objc_opt_respondsToSelector(WeakRetained, "quicSocket:didReadData:withTag:") & 1) != 0 )
  {
    v14 = objc_retain(self->currentRead);
    delegateQueue = (NSObject *)self->delegateQueue;
    v17 = _NSConcreteStackBlock;
    v18 = 3254779904LL;
    v19 = sub_1000446DC;
    v20 = &unk_1007188C0;
    v21 = objc_retain(v13);
    v22 = self;
    v23 = objc_retain(v11);
    v24 = v14;
    v16 = objc_retain(v14);
    dispatch_async(delegateQueue, &v17);
    objc_release(v24);
    objc_release(v23);
    objc_release(v21);
    objc_release(v16);
  }
  -[DLWQuicSocket endCurrentRead](self, "endCurrentRead", v17, v18, v19, v20);
  objc_release(v13);
  objc_release(v11);
}
