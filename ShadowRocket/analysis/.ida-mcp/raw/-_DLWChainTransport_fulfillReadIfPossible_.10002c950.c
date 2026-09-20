// -[DLWChainTransport fulfillReadIfPossible] @ 0x10002c950
void __cdecl -[DLWChainTransport fulfillReadIfPossible](DLWChainTransport *self, SEL a2)
{
  DLWChainTransport *i; // x19
  GCDAsyncReadPacket *v3; // x20
  unsigned __int64 v4; // x0
  unsigned __int64 v5; // x20
  GCDAsyncSocketPreBuffer *v6; // x21
  GCDAsyncReadPacket *v7; // x20

  for ( i = self; ; self = i )
  {
    -[DLWChainTransport dequeueReadIfNeeded](self, "dequeueReadIfNeeded");
    v3 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](i, "currentRead"));
    objc_release(v3);
    if ( !v3 )
      break;
    v4 = -[DLWChainTransport availableBufferedDataLength](i, "availableBufferedDataLength");
    if ( !v4
      || (v5 = v4,
          v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport readBuffer](i, "readBuffer")),
          LODWORD(v5) = -[DLWChainTransport completeCurrentReadWithBytes:availableBytes:fromPreBuffer:](
                          i,
                          "completeCurrentReadWithBytes:availableBytes:fromPreBuffer:",
                          -[GCDAsyncSocketPreBuffer readBuffer](v6, "readBuffer"),
                          v5,
                          1),
          objc_release(v6),
          !(_DWORD)v5) )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](i, "currentRead"));
      -[DLWChainTransport readRawDataWithTag:](i, "readRawDataWithTag:", v7->tag);
      objc_release(v7);
      return;
    }
    -[DLWChainTransport completeCurrentRead](i, "completeCurrentRead");
  }
}
