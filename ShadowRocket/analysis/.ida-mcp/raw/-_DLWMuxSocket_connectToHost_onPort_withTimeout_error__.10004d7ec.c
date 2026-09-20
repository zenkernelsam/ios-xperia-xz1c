// -[DLWMuxSocket connectToHost:onPort:withTimeout:error:] @ 0x10004d7ec
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMuxSocket connectToHost:onPort:withTimeout:error:](
        DLWMuxSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        double a5,
        id *a6)
{
  return -[DLWMuxSocket connectToHost:onPort:viaInterface:withTimeout:error:](
           self,
           "connectToHost:onPort:viaInterface:withTimeout:error:",
           a3,
           a4,
           0,
           a6,
           a5);
}
