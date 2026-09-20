// -[DLWStreamRelaySocket connectedAddress] @ 0x1000fafdc
id __cdecl -[DLWStreamRelaySocket connectedAddress](DLWStreamRelaySocket *self, SEL a2)
{
  DLWChainSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket connectedAddress](v2, "connectedAddress"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
