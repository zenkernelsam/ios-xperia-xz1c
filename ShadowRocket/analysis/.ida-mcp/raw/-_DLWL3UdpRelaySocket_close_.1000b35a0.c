// -[DLWL3UdpRelaySocket close] @ 0x1000b35a0 size=0x64
void __cdecl -[DLWL3UdpRelaySocket close](DLWL3UdpRelaySocket *self, SEL a2)
{
  DLWUDPTunnelSession *session; // x0
  DLWUDPTunnelSession *v4; // x0

  -[DLWRelaySocket setClosed:](self, "setClosed:", 1);
  -[DLWRelaySocket setDelegate:](self, "setDelegate:", 0);
  session = self->_session;
  if ( session )
  {
    -[DLWUDPTunnelSession setDelegate:](session, "setDelegate:", 0);
    -[DLWUDPTunnelSession close](self->_session, "close");
    v4 = self->_session;
    self->_session = 0;
    objc_release(v4);
  }
}