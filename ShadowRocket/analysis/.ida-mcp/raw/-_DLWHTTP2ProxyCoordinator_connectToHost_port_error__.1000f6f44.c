// -[DLWHTTP2ProxyCoordinator connectToHost:port:error:] @ 0x1000f6f44
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWHTTP2ProxyCoordinator connectToHost:port:error:](
        DLWHTTP2ProxyCoordinator *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id *a5)
{
  return -[DLWHTTP2ProxyCoordinator connectToHost:port:server:group:error:](
           self,
           "connectToHost:port:server:group:error:",
           a3,
           a4,
           0,
           0,
           a5);
}
