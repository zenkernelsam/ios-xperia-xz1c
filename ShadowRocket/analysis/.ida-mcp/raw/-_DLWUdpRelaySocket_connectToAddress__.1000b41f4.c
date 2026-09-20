// -[DLWUdpRelaySocket connectToAddress:] @ 0x1000b41f4
void __cdecl -[DLWUdpRelaySocket connectToAddress:](DLWUdpRelaySocket *self, SEL a2, id a3)
{
  id v4; // x20
  DLWUdpSocket *v5; // x19

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  -[DLWUdpSocket connectToAddress:](v5, "connectToAddress:", v4);
  objc_release(v4);
  objc_release(v5);
}
