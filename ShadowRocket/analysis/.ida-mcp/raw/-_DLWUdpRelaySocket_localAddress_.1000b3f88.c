// -[DLWUdpRelaySocket localAddress] @ 0x1000b3f88
id __cdecl -[DLWUdpRelaySocket localAddress](DLWUdpRelaySocket *self, SEL a2)
{
  DLWUdpSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket localAddress](v2, "localAddress"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
