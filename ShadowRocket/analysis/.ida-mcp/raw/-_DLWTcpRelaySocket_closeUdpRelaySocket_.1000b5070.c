// -[DLWTcpRelaySocket closeUdpRelaySocket] @ 0x1000b5070
void __cdecl -[DLWTcpRelaySocket closeUdpRelaySocket](DLWTcpRelaySocket *self, SEL a2)
{
  DLWRelaySocket *v3; // x20
  DLWRelaySocket *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket udpRelaySocket](self, "udpRelaySocket"));
    -[DLWTcpRelaySocket setUdpRelaySocket:](self, "setUdpRelaySocket:", 0);
    -[DLWRelaySocket setDelegate:](v4, "setDelegate:", 0);
    -[DLWRelaySocket close](v4, "close");
    objc_release(v4);
  }
  -[DLWTcpRelaySocket setUdpRelayHost:](self, "setUdpRelayHost:", 0);
  -[DLWTcpRelaySocket setUdpRelayPort:](self, "setUdpRelayPort:", 0);
}
