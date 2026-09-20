// -[DLWTcpStream tcpMatchTimerDidFire] @ 0x10017fa60
void __cdecl -[DLWTcpStream tcpMatchTimerDidFire](DLWTcpStream *self, SEL a2)
{
  if ( -[DLWTcpStream matchTimerActive](self, "matchTimerActive") )
  {
    if ( (-[DLWBaseStream flags](self, "flags") & 0x4000000) != 0 )
    {
      -[DLWTcpStream cancelTimer](self, "cancelTimer");
    }
    else if ( (-[DLWBaseStream flags](self, "flags") & 0x10000000) == 0 )
    {
      -[DLWTcpStream matchRequestWithState:](self, "matchRequestWithState:", 1);
    }
  }
}
