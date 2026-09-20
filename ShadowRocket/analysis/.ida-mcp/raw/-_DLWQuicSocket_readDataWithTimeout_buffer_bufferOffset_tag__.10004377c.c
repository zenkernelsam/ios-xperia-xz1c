// -[DLWQuicSocket readDataWithTimeout:buffer:bufferOffset:tag:] @ 0x10004377c
void __cdecl -[DLWQuicSocket readDataWithTimeout:buffer:bufferOffset:tag:](
        DLWQuicSocket *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        signed __int64 a6)
{
  -[DLWQuicSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    self,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    a4,
    a5,
    0,
    a6,
    a3);
}
