// -[DLWDNSCryptSocket setTcpSocket:] @ 0x10007e8e0 size=0x14
void __cdecl -[DLWDNSCryptSocket setTcpSocket:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_tcpSocket, a3);
}