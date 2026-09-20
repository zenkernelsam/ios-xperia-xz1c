// -[DLWQuicSocket readDataToData:withTimeout:maxLength:tag:] @ 0x100043a48
void __cdecl -[DLWQuicSocket readDataToData:withTimeout:maxLength:tag:](
        DLWQuicSocket *self,
        SEL a2,
        id a3,
        double a4,
        unsigned __int64 a5,
        signed __int64 a6)
{
  -[DLWQuicSocket readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:](
    self,
    "readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:",
    a3,
    0,
    0,
    a5,
    a6,
    a4);
}
