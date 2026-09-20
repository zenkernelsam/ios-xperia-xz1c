// -[DLWTcpRelaySocket udpSocket:didConnectToAddress:] @ 0x1000b74d0
void __cdecl -[DLWTcpRelaySocket udpSocket:didConnectToAddress:](DLWTcpRelaySocket *self, SEL a2, id a3, id a4)
{
  -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", a4);
}
