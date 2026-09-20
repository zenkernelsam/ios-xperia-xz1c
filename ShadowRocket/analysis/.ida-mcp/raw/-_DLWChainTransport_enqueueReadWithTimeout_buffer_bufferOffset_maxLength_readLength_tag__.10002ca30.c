// -[DLWChainTransport enqueueReadWithTimeout:buffer:bufferOffset:maxLength:readLength:tag:] @ 0x10002ca30
void __cdecl -[DLWChainTransport enqueueReadWithTimeout:buffer:bufferOffset:maxLength:readLength:tag:](
        DLWChainTransport *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        unsigned __int64 a6,
        unsigned __int64 a7,
        signed __int64 a8)
{
  id v14; // x19
  GCDAsyncReadPacket *v15; // x21
  NSMutableArray *v16; // x22

  v14 = objc_retain(a4);
  if ( (unsigned __int64)objc_msgSend(v14, "length") >= a5 )
  {
    v15 = -[GCDAsyncReadPacket initWithData:startOffset:maxLength:timeout:readLength:terminator:tag:](
            objc_alloc(&OBJC_CLASS___GCDAsyncReadPacket),
            "initWithData:startOffset:maxLength:timeout:readLength:terminator:tag:",
            v14,
            a5,
            a6,
            a7,
            0,
            a8,
            a3);
    v16 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readQueue](self, "readQueue"));
    -[NSMutableArray addObject:](v16, "addObject:", v15);
    objc_release(v16);
    -[DLWChainTransport fulfillReadIfPossible](self, "fulfillReadIfPossible");
    objc_release(v15);
  }
  objc_release(v14);
}
