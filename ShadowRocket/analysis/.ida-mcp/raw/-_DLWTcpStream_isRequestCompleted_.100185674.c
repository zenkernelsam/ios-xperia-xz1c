// -[DLWTcpStream isRequestCompleted] @ 0x100185674
bool __cdecl -[DLWTcpStream isRequestCompleted](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 1) & 1;
}
