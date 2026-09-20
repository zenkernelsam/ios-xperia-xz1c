// -[DLWTcpStream acknowledgeTcpBytes:] @ 0x100181354
void __cdecl -[DLWTcpStream acknowledgeTcpBytes:](DLWTcpStream *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v5; // x0
  unsigned __int64 v6; // x21
  unsigned __int64 v7; // x0
  unsigned __int64 v8; // x20
  __int64 v9; // x20

  v5 = -[DLWTcpStream ackLength](self, "ackLength");
  if ( v5 >= a3 )
    v6 = a3;
  else
    v6 = v5;
  if ( -[DLWTcpStream pcb](self, "pcb") && v6 )
  {
    -[DLWTcpStream setAckLength:](self, "setAckLength:", (char *)-[DLWTcpStream ackLength](self, "ackLength") - v6);
    v7 = -[DLWTcpStream deferredAckLength](self, "deferredAckLength");
    v8 = v7 >= v6 ? v6 : v7;
    -[DLWTcpStream setDeferredAckLength:](
      self,
      "setDeferredAckLength:",
      (char *)-[DLWTcpStream deferredAckLength](self, "deferredAckLength") - v8);
    if ( -[DLWTcpStream pcb](self, "pcb") )
    {
      do
      {
        if ( v6 >= 0xFFFF )
          v9 = 0xFFFF;
        else
          v9 = v6;
        tcp_recved(-[DLWTcpStream pcb](self, "pcb"), v9);
        if ( !-[DLWTcpStream pcb](self, "pcb") )
          break;
        v6 -= v9;
      }
      while ( v6 );
    }
  }
}
