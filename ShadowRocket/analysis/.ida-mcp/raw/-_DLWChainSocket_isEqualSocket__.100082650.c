// -[DLWChainSocket isEqualSocket:] @ 0x100082650 size=0x70
bool __cdecl -[DLWChainSocket isEqualSocket:](DLWChainSocket *self, SEL a2, id a3)
{
  DLWTcpSocket *v4; // x20
  DLWTcpSocket *v5; // x21
  bool v6; // w19

  if ( self == a3 )
    return 1;
  v4 = (DLWTcpSocket *)objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWChainSocket socket](self, "socket"));
  v6 = v5 == v4;
  objc_release(v4);
  objc_release(v5);
  return v6;
}