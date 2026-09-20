// -[GCDAsyncSocket readDataWithTimeout:buffer:bufferOffset:tag:] @ 0x10021b748
void __cdecl -[GCDAsyncSocket readDataWithTimeout:buffer:bufferOffset:tag:](
        GCDAsyncSocket *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        signed __int64 a6)
{
  -[GCDAsyncSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    self,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    a4,
    a5,
    0,
    a6,
    a3);
}
