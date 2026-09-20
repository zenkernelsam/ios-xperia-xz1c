// -[DLWDNSCryptSocket setTcpTimeoutTimer:] @ 0x10007e9d8 size=0x14
void __cdecl -[DLWDNSCryptSocket setTcpTimeoutTimer:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_tcpTimeoutTimer, a3);
}