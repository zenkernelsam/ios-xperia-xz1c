// -[DLWTcpSocket lwipSocket:didWriteDataWithTag:] @ 0x100160ee0
void __cdecl -[DLWTcpSocket lwipSocket:didWriteDataWithTag:](DLWTcpSocket *self, SEL a2, id a3, signed __int64 a4)
{
  -[DLWTcpSocket notifyTransportDidWriteDataWithTag:](self, "notifyTransportDidWriteDataWithTag:", a4);
}
