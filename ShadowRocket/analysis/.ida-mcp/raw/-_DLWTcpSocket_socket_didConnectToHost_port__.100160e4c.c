// -[DLWTcpSocket socket:didConnectToHost:port:] @ 0x100160e4c
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWTcpSocket socket:didConnectToHost:port:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  -[DLWTcpSocket notifyTransportDidConnectToHost:port:](self, "notifyTransportDidConnectToHost:port:", a4, a5);
}
