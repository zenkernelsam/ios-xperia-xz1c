// -[DLWChainSocket isConnected] @ 0x100082284 size=0x3c
bool __cdecl -[DLWChainSocket isConnected](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v2; // x19
  unsigned __int8 v3; // w20

  v2 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v3 = -[DLWTcpSocket isConnected](v2, "isConnected");
  objc_release(v2);
  return v3;
}