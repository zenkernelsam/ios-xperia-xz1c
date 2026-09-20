// -[DLWDNSCryptSocket setTcpServer:] @ 0x10007ea44 size=0x14
void __cdecl -[DLWDNSCryptSocket setTcpServer:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_tcpServer, a3);
}