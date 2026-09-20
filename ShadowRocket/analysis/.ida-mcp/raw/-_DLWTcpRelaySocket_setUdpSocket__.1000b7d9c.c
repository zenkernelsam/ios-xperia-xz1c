// -[DLWTcpRelaySocket setUdpSocket:] @ 0x1000b7d9c
void __cdecl -[DLWTcpRelaySocket setUdpSocket:](DLWTcpRelaySocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_udpSocket, a3);
}
