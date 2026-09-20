// -[DLWTcpSocket quicSocket:didWriteDataWithTag:] @ 0x100160e30
void __cdecl -[DLWTcpSocket quicSocket:didWriteDataWithTag:](DLWTcpSocket *self, SEL a2, id a3, signed __int64 a4)
{
  -[DLWTcpSocket notifyTransportDidWriteDataWithTag:](self, "notifyTransportDidWriteDataWithTag:", a4);
}
