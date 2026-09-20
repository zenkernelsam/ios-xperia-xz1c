// -[DLWTcpSocket readDataToLength:withTimeout:tag:] @ 0x10015b828
void __cdecl -[DLWTcpSocket readDataToLength:withTimeout:tag:](
        DLWTcpSocket *self,
        SEL a2,
        unsigned __int64 a3,
        double a4,
        signed __int64 a5)
{
  -[DLWTcpSocket readDataToLength:withTimeout:buffer:bufferOffset:tag:](
    self,
    "readDataToLength:withTimeout:buffer:bufferOffset:tag:",
    a3,
    0,
    0,
    a5,
    a4);
}
