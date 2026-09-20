// -[DLWL3UdpRelaySocket udpSessionDidClose:] @ 0x1000b3ce0 size=0x24
void __cdecl -[DLWL3UdpRelaySocket udpSessionDidClose:](DLWL3UdpRelaySocket *self, SEL a2, id a3)
{
  -[DLWRelaySocket notifyDelegateDidClose](self, "notifyDelegateDidClose", a3);
  -[DLWL3UdpRelaySocket close](self, "close");
}