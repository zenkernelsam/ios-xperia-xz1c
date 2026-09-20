// -[DLWQuicSocket readDataToLength:withTimeout:tag:] @ 0x1000438cc
void __cdecl -[DLWQuicSocket readDataToLength:withTimeout:tag:](
        DLWQuicSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        signed __int64 a5)
{
  -[DLWQuicSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
    self,
    "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
    a3,
    0,
    0,
    a5,
    a4);
}
