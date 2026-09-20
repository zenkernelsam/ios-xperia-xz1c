// -[DLWTcpSocket connectToAddress:withTimeout:error:] @ 0x10015b0b0
bool __cdecl -[DLWTcpSocket connectToAddress:withTimeout:error:](DLWTcpSocket *self, SEL a2, id a3, double a4, id *a5)
{
  return -[DLWTcpSocket connectToAddress:viaInterface:withTimeout:error:](
           self,
           "connectToAddress:viaInterface:withTimeout:error:",
           a3,
           0,
           a5,
           a4);
}
