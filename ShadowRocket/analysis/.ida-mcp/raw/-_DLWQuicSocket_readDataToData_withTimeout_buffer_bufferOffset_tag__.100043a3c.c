// -[DLWQuicSocket readDataToData:withTimeout:buffer:bufferOffset:tag:] @ 0x100043a3c
void __cdecl -[DLWQuicSocket readDataToData:withTimeout:buffer:bufferOffset:tag:](
        DLWQuicSocket *self,
        SEL a2,
        id a3,
        double a4,
        id a5,
        unsigned __int64 a6,
        signed __int64 a7)
{
  -[DLWQuicSocket readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:](
    self,
    "readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:",
    a3,
    a5,
    a6,
    0,
    a7,
    a4);
}
