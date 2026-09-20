// -[DLWRelaySocket isProxySocket] @ 0x1000b24b8
bool __cdecl -[DLWRelaySocket isProxySocket](DLWRelaySocket *self, SEL a2)
{
  DLWServer *v2; // x0
  bool v3; // w19

  v2 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket server](self, "server"));
  v3 = v2 != 0;
  objc_release(v2);
  return v3;
}
