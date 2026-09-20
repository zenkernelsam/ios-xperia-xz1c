// -[DLWTcpStream isResponseHeaderCompleted] @ 0x10018568c
bool __cdecl -[DLWTcpStream isResponseHeaderCompleted](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 5) & 1;
}
