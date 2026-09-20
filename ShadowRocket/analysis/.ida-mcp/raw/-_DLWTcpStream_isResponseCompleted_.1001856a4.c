// -[DLWTcpStream isResponseCompleted] @ 0x1001856a4
bool __cdecl -[DLWTcpStream isResponseCompleted](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 3) & 1;
}
