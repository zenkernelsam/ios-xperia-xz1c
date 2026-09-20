// -[DLWL3UdpRelaySocket localAddress] @ 0x1000b3b30 size=0x10
id __cdecl -[DLWL3UdpRelaySocket localAddress](DLWL3UdpRelaySocket *self, SEL a2)
{
  return -[DLWUDPTunnelSession localAddress](self->_session, "localAddress");
}