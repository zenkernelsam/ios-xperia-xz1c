// -[DLWUdpRelaySocket udpSocket:didConnectToAddress:] @ 0x1000b456c
void __cdecl -[DLWUdpRelaySocket udpSocket:didConnectToAddress:](DLWUdpRelaySocket *self, SEL a2, id a3, id a4)
{
  -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", a4);
}
