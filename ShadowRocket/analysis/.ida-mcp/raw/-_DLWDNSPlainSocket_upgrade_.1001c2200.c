// -[DLWDNSPlainSocket upgrade] @ 0x1001c2200 size=0x68
bool __cdecl -[DLWDNSPlainSocket upgrade](DLWDNSPlainSocket *self, SEL a2)
{
  DLWRelaySocket *v3; // x20
  DLWUdpSocket *v4; // x19
  _BOOL8 v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket relay](self, "relay"));
  objc_release(v3);
  if ( v3 )
    return -[DLWDNSPlainSocket upgradeRelay](self, "upgradeRelay");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWDNSPlainSocket socket](self, "socket"));
  v5 = -[DLWUdpSocket upgrade](v4, "upgrade");
  objc_release(v4);
  return v5;
}