// -[DLWDNSCryptSocket setTcpRequests:] @ 0x10007e970 size=0x14
void __cdecl -[DLWDNSCryptSocket setTcpRequests:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_tcpRequests, a3);
}