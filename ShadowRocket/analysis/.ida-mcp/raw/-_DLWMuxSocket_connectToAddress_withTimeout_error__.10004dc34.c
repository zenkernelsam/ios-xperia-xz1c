// -[DLWMuxSocket connectToAddress:withTimeout:error:] @ 0x10004dc34
bool __cdecl -[DLWMuxSocket connectToAddress:withTimeout:error:](DLWMuxSocket *self, SEL a2, id a3, double a4, id *a5)
{
  return -[DLWMuxSocket connectToAddress:viaInterface:withTimeout:error:](
           self,
           "connectToAddress:viaInterface:withTimeout:error:",
           a3,
           0,
           a5,
           a4);
}
