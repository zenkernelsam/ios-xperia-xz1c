// -[DLWTcpSocket synchronouslySetDelegate:] @ 0x10015ab5c
void __cdecl -[DLWTcpSocket synchronouslySetDelegate:](DLWTcpSocket *self, SEL a2, id a3)
{
  -[DLWTcpSocket setDelegate:synchronously:](self, "setDelegate:synchronously:", a3, 1);
}
