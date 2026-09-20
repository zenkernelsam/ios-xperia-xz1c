// -[DLWTcpSocket quicSocket:didReadData:withTag:] @ 0x100160e24
void __cdecl -[DLWTcpSocket quicSocket:didReadData:withTag:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  -[DLWTcpSocket notifyTransportDidReadData:withTag:](self, "notifyTransportDidReadData:withTag:", a4, a5);
}
