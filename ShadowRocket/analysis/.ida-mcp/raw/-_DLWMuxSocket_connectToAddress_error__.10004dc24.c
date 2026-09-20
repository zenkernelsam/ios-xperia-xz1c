// -[DLWMuxSocket connectToAddress:error:] @ 0x10004dc24
bool __cdecl -[DLWMuxSocket connectToAddress:error:](DLWMuxSocket *self, SEL a2, id a3, id *a4)
{
  return -[DLWMuxSocket connectToAddress:viaInterface:withTimeout:error:](
           self,
           "connectToAddress:viaInterface:withTimeout:error:",
           a3,
           0,
           a4,
           -1.0);
}
