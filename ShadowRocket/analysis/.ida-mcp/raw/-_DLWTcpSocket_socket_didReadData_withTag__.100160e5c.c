// -[DLWTcpSocket socket:didReadData:withTag:] @ 0x100160e5c
void __cdecl -[DLWTcpSocket socket:didReadData:withTag:](DLWTcpSocket *self, SEL a2, id a3, id a4, signed __int64 a5)
{
  -[DLWTcpSocket notifyTransportDidReadData:withTag:](self, "notifyTransportDidReadData:withTag:", a4, a5);
}
