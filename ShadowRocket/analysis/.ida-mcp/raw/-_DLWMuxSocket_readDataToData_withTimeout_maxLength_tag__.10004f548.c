// -[DLWMuxSocket readDataToData:withTimeout:maxLength:tag:] @ 0x10004f548
void __cdecl -[DLWMuxSocket readDataToData:withTimeout:maxLength:tag:](
        DLWMuxSocket *self,
        SEL a2,
        id a3,
        double a4,
        unsigned __int64 a5,
        signed __int64 a6)
{
  -[DLWMuxSocket readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:](
    self,
    "readDataToData:withTimeout:buffer:bufferOffset:maxLength:tag:",
    a3,
    0,
    0,
    a5,
    a6,
    a4);
}
