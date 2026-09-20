// -[DLWTcpStream startTimer] @ 0x10017fa38
void __cdecl -[DLWTcpStream startTimer](DLWTcpStream *self, SEL a2)
{
  -[DLWTcpStream setMatchTimerActive:](self, "setMatchTimerActive:", 1);
  -[DLWTcpStream resumeTimer](self, "resumeTimer");
}
