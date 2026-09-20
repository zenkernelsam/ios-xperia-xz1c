// -[DLWChainTransport readDataWithTimeout:buffer:bufferOffset:maxLength:tag:] @ 0x10002caf8
void __cdecl -[DLWChainTransport readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
        DLWChainTransport *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  -[DLWChainTransport enqueueReadWithTimeout:buffer:bufferOffset:maxLength:readLength:tag:](
    self,
    "enqueueReadWithTimeout:buffer:bufferOffset:maxLength:readLength:tag:",
    a4,
    a5,
    a6,
    0,
    a7,
    a3);
}
