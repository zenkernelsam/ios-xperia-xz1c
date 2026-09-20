// -[GCDAsyncSocket connectToAddresses:withTimeout:error:] @ 0x100213aec
bool __cdecl -[GCDAsyncSocket connectToAddresses:withTimeout:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        double a4,
        id *a5)
{
  return -[GCDAsyncSocket connectToAddresses:viaInterface:withTimeout:error:](
           self,
           "connectToAddresses:viaInterface:withTimeout:error:",
           a3,
           0,
           a5,
           a4);
}
