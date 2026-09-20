// -[DLWTcpRelaySocket tcpSocket:didWriteDataWithTag:] @ 0x1000b6604
void __cdecl -[DLWTcpRelaySocket tcpSocket:didWriteDataWithTag:](
        DLWTcpRelaySocket *self,
        SEL a2,
        id a3,
        signed __int64 a4)
{
  unsigned __int64 v4; // x20
  unsigned __int64 v6; // x0

  if ( a4 >= 1 )
  {
    v4 = a4;
    v6 = -[DLWTcpRelaySocket pendingWriteBytes](self, "pendingWriteBytes", a3);
    if ( v6 < v4 )
      v4 = v6;
    -[DLWTcpRelaySocket setPendingWriteBytes:](
      self,
      "setPendingWriteBytes:",
      (char *)-[DLWTcpRelaySocket pendingWriteBytes](self, "pendingWriteBytes") - v4);
  }
}
