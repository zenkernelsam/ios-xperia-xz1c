// -[DLWStreamRelaySocket localAddress] @ 0x1000faf98
id __cdecl -[DLWStreamRelaySocket localAddress](DLWStreamRelaySocket *self, SEL a2)
{
  DLWChainSocket *v2; // x19
  id v3; // x20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWStreamRelaySocket socket](self, "socket"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket localAddress](v2, "localAddress"));
  objc_release(v2);
  return objc_autoreleaseReturnValue(v3);
}
