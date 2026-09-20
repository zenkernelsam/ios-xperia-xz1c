// -[DLWTcpSocket delegate] @ 0x10015ab50
// attributes: thunk
DLWTcpSocketDelegate *__cdecl -[DLWTcpSocket delegate](DLWTcpSocket *self, SEL a2)
{
  return -[DLWTcpSocket externalDelegate](self, "externalDelegate");
}
