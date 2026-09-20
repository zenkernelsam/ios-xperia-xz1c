// -[GCDAsyncSocket connectToHosts:onPort:error:] @ 0x100212e70
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[GCDAsyncSocket connectToHosts:onPort:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  return -[GCDAsyncSocket connectToHosts:onPort:withTimeout:error:](
           self,
           "connectToHosts:onPort:withTimeout:error:",
           a3,
           a4,
           a5,
           -1.0);
}
