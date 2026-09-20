// -[DLWTcpStream ackTcpRecved:] @ 0x10018140c
void __cdecl -[DLWTcpStream ackTcpRecved:](DLWTcpStream *self, SEL a2, signed __int64 a3)
{
  signed __int64 v5; // x20

  if ( -[DLWTcpStream pendingLength](self, "pendingLength") )
  {
    v5 = a3 & ~(a3 >> 63);
    if ( (-[DLWBaseStream flags](self, "flags") & 0x20000000) == 0 )
      v5 += -[DLWTcpStream deferredAckLength](self, "deferredAckLength");
  }
  else
  {
    v5 = -[DLWTcpStream ackLength](self, "ackLength");
  }
  -[DLWTcpStream acknowledgeTcpBytes:](self, "acknowledgeTcpBytes:", v5);
}
