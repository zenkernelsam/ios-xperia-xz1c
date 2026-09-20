// -[DLWTcpSocket socketDidSecure:] @ 0x100160e58
// attributes: thunk
void __cdecl -[DLWTcpSocket socketDidSecure:](DLWTcpSocket *self, SEL a2, id a3)
{
  -[DLWTcpSocket notifyTransportDidSecure](self, "notifyTransportDidSecure", a3);
}
