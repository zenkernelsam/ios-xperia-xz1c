// -[DLWMuxSession markSessionActive] @ 0x1000bc0dc size=0x2c
void __cdecl -[DLWMuxSession markSessionActive](DLWMuxSession *self, SEL a2)
{
  -[DLWMuxSession setIdleSince:](self, "setIdleSince:", 0.0);
  -[DLWMuxSession setIdleRefreshTimes:](self, "setIdleRefreshTimes:", 0);
}