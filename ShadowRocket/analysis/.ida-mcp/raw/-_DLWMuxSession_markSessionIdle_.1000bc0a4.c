// -[DLWMuxSession markSessionIdle] @ 0x1000bc0a4 size=0x38
void __cdecl -[DLWMuxSession markSessionIdle](DLWMuxSession *self, SEL a2)
{
  -[DLWMuxSession setIdleSince:](self, "setIdleSince:", CFAbsoluteTimeGetCurrent());
  -[DLWMuxSession setIdleRefreshTimes:](
    self,
    "setIdleRefreshTimes:",
    -[DLWMuxSession idleRefreshTimes](self, "idleRefreshTimes") + 1);
}