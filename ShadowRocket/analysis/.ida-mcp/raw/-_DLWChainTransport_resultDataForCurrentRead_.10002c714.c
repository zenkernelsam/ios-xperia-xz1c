// -[DLWChainTransport resultDataForCurrentRead] @ 0x10002c714
id __cdecl -[DLWChainTransport resultDataForCurrentRead](DLWChainTransport *self, SEL a2)
{
  GCDAsyncReadPacket *v2; // x0
  GCDAsyncReadPacket *v3; // x19
  NSData *v4; // x0
  NSUInteger v5; // x0
  unsigned __int64 originalBufferLength; // x8
  unsigned __int64 bytesDone; // x10
  unsigned __int64 v8; // x2
  NSData *v9; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
  v3 = v2;
  if ( v2->bufferOwner )
  {
    -[NSMutableData setLength:](v2->buffer, "setLength:", v2->bytesDone);
    v4 = objc_retain(v3->buffer);
  }
  else
  {
    v5 = -[NSMutableData length](v2->buffer, "length");
    originalBufferLength = v3->originalBufferLength;
    if ( v5 > originalBufferLength )
    {
      bytesDone = v3->bytesDone;
      if ( bytesDone + v3->startOffset <= originalBufferLength )
        v8 = v3->originalBufferLength;
      else
        v8 = bytesDone + v3->startOffset;
      -[NSMutableData setLength:](v3->buffer, "setLength:", v8);
    }
    v4 = objc_retainAutoreleasedReturnValue(
           +[NSData dataWithBytesNoCopy:length:freeWhenDone:](
             &OBJC_CLASS___NSData,
             "dataWithBytesNoCopy:length:freeWhenDone:",
             (char *)-[NSMutableData mutableBytes](v3->buffer, "mutableBytes") + v3->startOffset,
             v3->bytesDone,
             0));
  }
  v9 = v4;
  objc_release(v3);
  return objc_autoreleaseReturnValue(v9);
}
