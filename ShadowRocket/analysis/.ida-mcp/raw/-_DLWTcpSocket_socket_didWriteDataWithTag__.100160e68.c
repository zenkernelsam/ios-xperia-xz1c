// -[DLWTcpSocket socket:didWriteDataWithTag:] @ 0x100160e68
void __cdecl -[DLWTcpSocket socket:didWriteDataWithTag:](DLWTcpSocket *self, SEL a2, id a3, signed __int64 a4)
{
  -[DLWTcpSocket notifyTransportDidWriteDataWithTag:](self, "notifyTransportDidWriteDataWithTag:", a4);
}
