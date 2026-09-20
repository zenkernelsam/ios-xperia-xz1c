// -[DLWTcpSocket userData] @ 0x10015ae68
// attributes: thunk
id __cdecl -[DLWTcpSocket userData](DLWTcpSocket *self, SEL a2)
{
  return -[DLWTcpSocket localUserData](self, "localUserData");
}
