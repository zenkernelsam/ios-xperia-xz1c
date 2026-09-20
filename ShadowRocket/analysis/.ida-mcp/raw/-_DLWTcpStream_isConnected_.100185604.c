// -[DLWTcpStream isConnected] @ 0x100185604
bool __cdecl -[DLWTcpStream isConnected](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 9) & 1;
}
