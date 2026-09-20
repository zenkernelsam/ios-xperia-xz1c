// -[DLWChainTransport appendBufferedBytes:length:] @ 0x10002c120
void __cdecl -[DLWChainTransport appendBufferedBytes:length:](
        DLWChainTransport *self,
        SEL a2,
        const void *a3,
        unsigned __int64 a4)
{
  GCDAsyncSocketPreBuffer *v7; // x22
  GCDAsyncSocketPreBuffer *v8; // x22
  GCDAsyncSocketPreBuffer *v9; // x20

  if ( a3 )
  {
    if ( a4 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](self, "readBuffer"));
      -[GCDAsyncSocketPreBuffer ensureCapacityForWrite:](v7, "ensureCapacityForWrite:", a4);
      objc_release(v7);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](self, "readBuffer"));
      memcpy(-[GCDAsyncSocketPreBuffer writeBuffer](v8, "writeBuffer"), a3, a4);
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](self, "readBuffer"));
      -[GCDAsyncSocketPreBuffer didWrite:](v9, "didWrite:", a4);
      objc_release(v9);
    }
  }
}
