// -[DLWQuicSocket connectToAddress:error:] @ 0x10003fbd0
bool __cdecl -[DLWQuicSocket connectToAddress:error:](DLWQuicSocket *self, SEL a2, id a3, id *a4)
{
  return -[DLWQuicSocket connectToAddress:viaInterface:withTimeout:error:](
           self,
           "connectToAddress:viaInterface:withTimeout:error:",
           a3,
           0,
           a4,
           -1.0);
}
