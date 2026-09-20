// -[DLWRelaySocket setUdpPacketHeader:] @ 0x1000b2e44
void __cdecl -[DLWRelaySocket setUdpPacketHeader:](DLWRelaySocket *self, SEL a2, id a3)
{
  objc_storeStrong((id *)&self->_udpPacketHeader, a3);
}
