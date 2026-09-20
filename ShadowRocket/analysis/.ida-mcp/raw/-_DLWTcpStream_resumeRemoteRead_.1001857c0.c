// -[DLWTcpStream resumeRemoteRead] @ 0x1001857c0
void __cdecl -[DLWTcpStream resumeRemoteRead](DLWTcpStream *self, SEL a2)
{
  if ( (-[DLWBaseStream flags](self, "flags") & 0x400000) != 0 )
  {
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFBFFFFF);
    -[DLWTcpStream readSocketData](self, "readSocketData");
  }
}
