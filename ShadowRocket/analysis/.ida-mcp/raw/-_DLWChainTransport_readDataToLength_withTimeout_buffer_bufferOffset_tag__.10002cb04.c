// -[DLWChainTransport readDataToLength:withTimeout:buffer:bufferOffset:tag:] @ 0x10002cb04
void __cdecl -[DLWChainTransport readDataToLength:withTimeout:buffer:bufferOffset:tag:](
        DLWChainTransport *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  if ( a3 )
    -[DLWChainTransport enqueueReadWithTimeout:buffer:bufferOffset:maxLength:readLength:tag:](
      self,
      "enqueueReadWithTimeout:buffer:bufferOffset:maxLength:readLength:tag:",
      a5,
      a6,
      0,
      a3,
      a7,
      a4);
}
