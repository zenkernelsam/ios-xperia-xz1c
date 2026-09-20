// -[DLWTcpSocket transportEventDelegate] @ 0x10015bc78
// attributes: thunk
id __cdecl -[DLWTcpSocket transportEventDelegate](DLWTcpSocket *self, SEL a2)
{
  return -[DLWTcpSocket externalDelegate](self, "externalDelegate");
}
