// -[GCDAsyncReadPacket readLengthForTermWithPreBuffer:found:] @ 0x10020e978
unsigned __int64 __cdecl -[GCDAsyncReadPacket readLengthForTermWithPreBuffer:found:](
        GCDAsyncReadPacket *self,
        SEL a2,
        id a3,
        bool *a4)
{
  id v6; // x21
  void *v7; // x22
  void *v8; // x23

  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "readBuffer");
  v8 = objc_msgSend(v6, "availableBytes");
  objc_release(v6);
  return -[GCDAsyncReadPacket readLengthForTermWithReadBuffer:availableBytes:found:](
           self,
           "readLengthForTermWithReadBuffer:availableBytes:found:",
           v7,
           v8,
           a4);
}
