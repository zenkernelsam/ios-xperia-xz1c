// -[DLWTcpStream setSrcIP:] @ 0x100185bbc
void __cdecl -[DLWTcpStream setSrcIP:](DLWTcpStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_srcIP, a3);
}
