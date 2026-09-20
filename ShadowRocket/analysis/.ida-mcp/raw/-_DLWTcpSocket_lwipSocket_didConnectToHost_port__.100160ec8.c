// -[DLWTcpSocket lwipSocket:didConnectToHost:port:] @ 0x100160ec8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket lwipSocket:didConnectToHost:port:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  -[DLWTcpSocket notifyTransportDidConnectToHost:port:](self, "notifyTransportDidConnectToHost:port:", a4, a5);
}
