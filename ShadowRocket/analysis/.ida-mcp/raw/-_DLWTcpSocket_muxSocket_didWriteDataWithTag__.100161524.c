// -[DLWTcpSocket muxSocket:didWriteDataWithTag:] @ 0x100161524
void __cdecl -[DLWTcpSocket muxSocket:didWriteDataWithTag:](DLWTcpSocket *self, SEL a2, id a3, signed __int64 a4)
{
  -[DLWTcpSocket notifyTransportDidWriteDataWithTag:](self, "notifyTransportDidWriteDataWithTag:", a4);
}
