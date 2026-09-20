// -[GCDAsyncSocket connectToAddresses:error:] @ 0x100213adc
bool __cdecl -[GCDAsyncSocket connectToAddresses:error:](GCDAsyncSocket *self, SEL a2, id a3, id *a4)
{
  return -[GCDAsyncSocket connectToAddresses:viaInterface:withTimeout:error:](
           self,
           "connectToAddresses:viaInterface:withTimeout:error:",
           a3,
           0,
           a4,
           -1.0);
}
