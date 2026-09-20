// -[DLWTcpStream resumeTimer] @ 0x10017f954
void __cdecl -[DLWTcpStream resumeTimer](DLWTcpStream *self, SEL a2)
{
  unsigned int v3; // w21
  DLWTcpTunnel *v4; // x20

  if ( -[DLWTcpStream matchTimerActive](self, "matchTimerActive") )
  {
    v3 = asc_10055FDBE[self->matchType];
    v4 = objc_retainAutoreleasedReturnValue(+[DLWTcpTunnel sharedInstance](&OBJC_CLASS___DLWTcpTunnel, "sharedInstance"));
    -[DLWTcpTunnel scheduleMatchForStream:delay:](v4, "scheduleMatchForStream:delay:", self, 1000000LL * v3);
    objc_release(v4);
  }
}
