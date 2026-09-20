// -[DLWChainTransport completeCurrentReadWithBytes:availableBytes:fromPreBuffer:] @ 0x10002c234
bool __cdecl -[DLWChainTransport completeCurrentReadWithBytes:availableBytes:fromPreBuffer:](
        DLWChainTransport *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        bool a5)
{
  _BOOL4 v5; // w24
  GCDAsyncReadPacket *v9; // x0
  GCDAsyncReadPacket *v10; // x19
  bool v11; // w21
  size_t v12; // x21
  GCDAsyncSocketPreBuffer *v13; // x22
  GCDAsyncSocketPreBuffer *v14; // x20
  unsigned __int64 readLength; // x8
  unsigned __int64 bytesDone; // x9

  v5 = a5;
  v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
  v10 = v9;
  v11 = 0;
  if ( a4 && v9 )
  {
    v12 = -[GCDAsyncReadPacket readLengthForNonTermWithHint:](v9, "readLengthForNonTermWithHint:", a4);
    -[GCDAsyncReadPacket ensureCapacityForAdditionalDataOfLength:](v10, "ensureCapacityForAdditionalDataOfLength:", v12);
    memcpy(
      (char *)-[NSMutableData mutableBytes](v10->buffer, "mutableBytes") + v10->startOffset + v10->bytesDone,
      a3,
      v12);
    if ( v5 )
    {
      v13 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](self, "readBuffer"));
      -[GCDAsyncSocketPreBuffer didRead:](v13, "didRead:", v12);
      objc_release(v13);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](self, "readBuffer"));
      -[GCDAsyncSocketPreBuffer freeIfNeeded](v14, "freeIfNeeded");
      objc_release(v14);
    }
    else if ( a4 > v12 )
    {
      -[DLWChainTransport appendBufferedBytes:length:](self, "appendBufferedBytes:length:", &a3[v12], a4 - v12);
    }
    v10->bytesDone += v12;
    readLength = v10->readLength;
    bytesDone = v10->bytesDone;
    if ( readLength )
      v11 = bytesDone == readLength;
    else
      v11 = bytesDone != 0;
  }
  objc_release(v10);
  return v11;
}
