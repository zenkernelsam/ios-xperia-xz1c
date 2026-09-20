// -[DLWChainTransport availableBufferedDataLength] @ 0x10002c0e4
unsigned __int64 __cdecl -[DLWChainTransport availableBufferedDataLength](DLWChainTransport *self, SEL a2)
{
  GCDAsyncSocketPreBuffer *v2; // x19
  unsigned __int64 v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](self, "readBuffer"));
  v3 = -[GCDAsyncSocketPreBuffer availableBytes](v2, "availableBytes");
  objc_release(v2);
  return v3;
}
