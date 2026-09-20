// -[DLWLwipSocket connectToHost:onPort:error:] @ 0x10000f768 size=0x8
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWLwipSocket connectToHost:onPort:error:](
        DLWLwipSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  return -[DLWLwipSocket connectToHost:onPort:withTimeout:error:](
           self,
           "connectToHost:onPort:withTimeout:error:",
           a3,
           a4,
           a5,
           -1.0);
}