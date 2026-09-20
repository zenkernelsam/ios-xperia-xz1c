// -[DLWTcpStream setTlsSniffer:] @ 0x100185d28
void __cdecl -[DLWTcpStream setTlsSniffer:](DLWTcpStream *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_tlsSniffer, a3);
}
