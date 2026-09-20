// -[DLWTcpSocket preferOpenSSL] @ 0x10015afac
// attributes: thunk
bool __cdecl -[DLWTcpSocket preferOpenSSL](DLWTcpSocket *self, SEL a2)
{
  return -[DLWTcpSocket localPreferOpenSSL](self, "localPreferOpenSSL");
}
