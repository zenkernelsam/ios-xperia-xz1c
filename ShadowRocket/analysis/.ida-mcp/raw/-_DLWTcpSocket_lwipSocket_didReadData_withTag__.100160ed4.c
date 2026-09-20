// -[DLWTcpSocket lwipSocket:didReadData:withTag:] @ 0x100160ed4
void __cdecl -[DLWTcpSocket lwipSocket:didReadData:withTag:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  -[DLWTcpSocket notifyTransportDidReadData:withTag:](self, "notifyTransportDidReadData:withTag:", a4, a5);
}
