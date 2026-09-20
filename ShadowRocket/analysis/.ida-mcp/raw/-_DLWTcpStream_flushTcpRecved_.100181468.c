// -[DLWTcpStream flushTcpRecved] @ 0x100181468
void __cdecl -[DLWTcpStream flushTcpRecved](DLWTcpStream *self, SEL a2)
{
  if ( -[DLWTcpStream pcb](self, "pcb") )
  {
    if ( -[DLWTcpStream ackLength](self, "ackLength") )
    {
      -[DLWTcpStream acknowledgeTcpBytes:](self, "acknowledgeTcpBytes:", -[DLWTcpStream ackLength](self, "ackLength"));
      tcp_output(-[DLWTcpStream pcb](self, "pcb"));
    }
  }
}
