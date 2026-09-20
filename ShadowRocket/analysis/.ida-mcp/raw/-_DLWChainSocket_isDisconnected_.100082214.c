// -[DLWChainSocket isDisconnected] @ 0x100082214 size=0x70
bool __cdecl -[DLWChainSocket isDisconnected](DLWChainSocket *self, SEL a2)
{
  DLWTcpSocket *v3; // x19
  DLWTcpSocket *v4; // x21
  unsigned __int8 v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
    v5 = -[DLWTcpSocket isDisconnected](v4, "isDisconnected");
    objc_release(v4);
  }
  else
  {
    v5 = 1;
  }
  objc_release(v3);
  return v5;
}