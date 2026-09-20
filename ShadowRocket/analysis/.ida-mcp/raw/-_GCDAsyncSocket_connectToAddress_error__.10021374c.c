// -[GCDAsyncSocket connectToAddress:error:] @ 0x10021374c
bool __cdecl -[GCDAsyncSocket connectToAddress:error:](GCDAsyncSocket *self, SEL a2, id a3, id *a4)
{
  return -[GCDAsyncSocket connectToAddress:viaInterface:withTimeout:error:](
           self,
           "connectToAddress:viaInterface:withTimeout:error:",
           a3,
           0,
           a4,
           -1.0);
}
