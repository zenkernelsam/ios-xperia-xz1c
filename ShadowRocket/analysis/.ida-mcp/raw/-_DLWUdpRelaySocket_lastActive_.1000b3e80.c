// -[DLWUdpRelaySocket lastActive] @ 0x1000b3e80
double __cdecl -[DLWUdpRelaySocket lastActive](DLWUdpRelaySocket *self, SEL a2)
{
  DLWUdpSocket *v2; // x19
  double v3; // d0
  double v4; // d8

  v2 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  -[DLWUdpSocket lastActive](v2, "lastActive");
  v4 = v3;
  objc_release(v2);
  return v4;
}
