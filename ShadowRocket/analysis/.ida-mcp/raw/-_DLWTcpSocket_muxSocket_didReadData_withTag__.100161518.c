// -[DLWTcpSocket muxSocket:didReadData:withTag:] @ 0x100161518
void __cdecl -[DLWTcpSocket muxSocket:didReadData:withTag:](
        DLWTcpSocket *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  -[DLWTcpSocket notifyTransportDidReadData:withTag:](self, "notifyTransportDidReadData:withTag:", a4, a5);
}
