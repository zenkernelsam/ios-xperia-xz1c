// -[DLWQuicSocket connectToAddress:withTimeout:error:] @ 0x10003fbe0
bool __cdecl -[DLWQuicSocket connectToAddress:withTimeout:error:](
        DLWQuicSocket *self,
        SEL a2,
        id a3,
        double a4,
        id *a5)
{
  return -[DLWQuicSocket connectToAddress:viaInterface:withTimeout:error:](
           self,
           "connectToAddress:viaInterface:withTimeout:error:",
           a3,
           0,
           a5,
           a4);
}
