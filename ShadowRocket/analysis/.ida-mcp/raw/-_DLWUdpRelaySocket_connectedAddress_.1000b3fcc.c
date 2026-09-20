// -[DLWUdpRelaySocket connectedAddress] @ 0x1000b3fcc
id __cdecl -[DLWUdpRelaySocket connectedAddress](DLWUdpRelaySocket *self, SEL a2)
{
  DLWUdpSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWUdpRelaySocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket connectedAddress](v2, "connectedAddress"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
