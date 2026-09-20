// -[DLWDNSCryptSocket setUdpSocket:] @ 0x10007e8bc size=0x14
void __cdecl -[DLWDNSCryptSocket setUdpSocket:](DLWDNSCryptSocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_udpSocket, a3);
}