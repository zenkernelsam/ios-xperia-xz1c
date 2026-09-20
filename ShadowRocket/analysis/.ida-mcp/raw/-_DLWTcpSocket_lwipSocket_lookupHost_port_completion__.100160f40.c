// -[DLWTcpSocket lwipSocket:lookupHost:port:completion:] @ 0x100160f40
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket lwipSocket:lookupHost:port:completion:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        id a6)
{
  -[DLWTcpSocket lookupHostForLwipSocket:port:completionHandler:](
    self,
    "lookupHostForLwipSocket:port:completionHandler:",
    a4,
    a5,
    a6);
}
