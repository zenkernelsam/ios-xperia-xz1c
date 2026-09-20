// -[DLWTcpSocket lwipSocketDidSecure:] @ 0x100160ee8
// attributes: thunk
void __cdecl -[DLWTcpSocket lwipSocketDidSecure:](DLWTcpSocket *self, SEL a2, id a3)
{
  -[DLWTcpSocket notifyTransportDidSecure](self, "notifyTransportDidSecure", a3);
}
