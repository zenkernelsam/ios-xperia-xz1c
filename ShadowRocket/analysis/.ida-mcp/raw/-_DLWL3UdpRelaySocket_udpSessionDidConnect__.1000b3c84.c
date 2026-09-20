// -[DLWL3UdpRelaySocket udpSessionDidConnect:] @ 0x1000b3c84 size=0x5c
void __cdecl -[DLWL3UdpRelaySocket udpSessionDidConnect:](DLWL3UdpRelaySocket *self, SEL a2, id a3)
{
  NSData *v4; // x20

  -[DLWRelaySocket setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
  -[DLWTimerRelaySocket updateIdle](self, "updateIdle");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWUDPTunnelSession address](self->_session, "address"));
  -[DLWRelaySocket notifyDelegateDidConnectToAddress:](self, "notifyDelegateDidConnectToAddress:", v4);
  objc_release(v4);
}