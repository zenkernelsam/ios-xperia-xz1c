// -[DLWTcpSocket isFastOpenEnabled] @ 0x10015b028
// attributes: thunk
bool __cdecl -[DLWTcpSocket isFastOpenEnabled](DLWTcpSocket *self, SEL a2)
{
  return -[DLWTcpSocket localFastOpenEnabled](self, "localFastOpenEnabled");
}
