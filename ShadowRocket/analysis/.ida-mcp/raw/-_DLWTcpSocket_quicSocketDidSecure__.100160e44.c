// -[DLWTcpSocket quicSocketDidSecure:] @ 0x100160e44
// attributes: thunk
void __cdecl -[DLWTcpSocket quicSocketDidSecure:](DLWTcpSocket *self, SEL a2, id a3)
{
  -[DLWTcpSocket notifyTransportDidSecure](self, "notifyTransportDidSecure", a3);
}
