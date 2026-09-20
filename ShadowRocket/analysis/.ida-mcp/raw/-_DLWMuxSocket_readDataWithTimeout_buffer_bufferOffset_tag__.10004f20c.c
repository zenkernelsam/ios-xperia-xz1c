// -[DLWMuxSocket readDataWithTimeout:buffer:bufferOffset:tag:] @ 0x10004f20c
void __cdecl -[DLWMuxSocket readDataWithTimeout:buffer:bufferOffset:tag:](
        DLWMuxSocket *self,
        SEL a2,
        double a3,
        id a4,
        unsigned __int64 a5,
        signed __int64 a6)
{
  -[DLWMuxSocket readDataWithTimeout:buffer:bufferOffset:maxLength:tag:](
    self,
    "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:",
    a4,
    a5,
    0,
    a6,
    a3);
}
