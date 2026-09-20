// -[GCDAsyncSocket acceptOnInterface:port:error:] @ 0x100210c08
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[GCDAsyncSocket acceptOnInterface:port:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  return -[GCDAsyncSocket acceptOnInterface:port:backlog:error:](
           self,
           "acceptOnInterface:port:backlog:error:",
           a3,
           a4,
           128,
           a5);
}
