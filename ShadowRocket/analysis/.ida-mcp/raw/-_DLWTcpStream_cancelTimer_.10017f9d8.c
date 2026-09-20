// -[DLWTcpStream cancelTimer] @ 0x10017f9d8
void __cdecl -[DLWTcpStream cancelTimer](DLWTcpStream *self, SEL a2)
{
  DLWTcpTunnel *v3; // x20

  if ( -[DLWTcpStream matchTimerActive](self, "matchTimerActive") )
  {
    -[DLWTcpStream setMatchTimerActive:](self, "setMatchTimerActive:", 0);
    v3 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
    -[DLWTcpTunnel cancelMatchForStream:](v3, "cancelMatchForStream:", self);
    objc_release(v3);
  }
}
