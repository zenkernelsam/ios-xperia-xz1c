// -[DLWTcpStream isRequestHeaderCompleted] @ 0x10018565c
bool __cdecl -[DLWTcpStream isRequestHeaderCompleted](DLWTcpStream *self, SEL a2)
{
  return (-[DLWBaseStream flags](self, "flags") >> 2) & 1;
}
