// -[GCDAsyncSocket acceptOnInterface:port:backlog:error:] @ 0x100210c14
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[GCDAsyncSocket acceptOnInterface:port:backlog:error:](
        GCDAsyncSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        int a5,
        id *a6)
{
  return -[GCDAsyncSocket acceptOnInterface:port:backlog:cellular:error:](
           self,
           "acceptOnInterface:port:backlog:cellular:error:",
           a3,
           a4,
           128,
           0,
           a6);
}
