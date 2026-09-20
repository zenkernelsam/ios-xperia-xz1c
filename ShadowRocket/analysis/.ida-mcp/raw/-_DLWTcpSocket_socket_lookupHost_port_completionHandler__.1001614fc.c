// -[DLWTcpSocket socket:lookupHost:port:completionHandler:] @ 0x1001614fc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket socket:lookupHost:port:completionHandler:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        id a6)
{
  -[DLWTcpSocket lookupHost:port:completionHandler:](self, "lookupHost:port:completionHandler:", a4, a5, a6);
}
