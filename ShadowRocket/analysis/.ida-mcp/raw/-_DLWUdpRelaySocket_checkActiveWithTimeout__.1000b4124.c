// -[DLWUdpRelaySocket checkActiveWithTimeout:] @ 0x1000b4124
void __cdecl -[DLWUdpRelaySocket checkActiveWithTimeout:](DLWUdpRelaySocket *self, SEL a2, double a3)
{
  DLWUdpSocket *v4; // x19

  v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  -[DLWUdpSocket checkActiveWithTimeout:](v4, "checkActiveWithTimeout:", a3);
  objc_release(v4);
}
