// -[DLWL3UdpRelaySocket connectedAddress] @ 0x1000b3b40 size=0x10
id __cdecl -[DLWL3UdpRelaySocket connectedAddress](DLWL3UdpRelaySocket *self, SEL a2)
{
  return -[DLWUDPTunnelSession address](self->_session, "address");
}