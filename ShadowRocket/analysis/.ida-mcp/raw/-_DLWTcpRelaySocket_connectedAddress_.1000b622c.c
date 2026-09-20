// -[DLWTcpRelaySocket connectedAddress] @ 0x1000b622c
id __cdecl -[DLWTcpRelaySocket connectedAddress](DLWTcpRelaySocket *self, SEL a2)
{
  DLWChainSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWTcpRelaySocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket connectedAddress](v2, "connectedAddress"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
