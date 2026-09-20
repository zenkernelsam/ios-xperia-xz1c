// -[DLWMkcpConnection connectWithHost:port:] @ 0x10044cd98
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWMkcpConnection connectWithHost:port:](DLWMkcpConnection *self, SEL a2, id a3, unsigned __int16 a4)
{
  return -[DLWMkcpConnection connectWithHost:port:withTimeout:](self, "connectWithHost:port:withTimeout:", a3, a4, -1.0);
}
