// -[DLWMuxSession canRefreshIdle] @ 0x1000bc088 size=0x1c
bool __cdecl -[DLWMuxSession canRefreshIdle](DLWMuxSession *self, SEL a2)
{
  return -[DLWMuxSession idleRefreshTimes](self, "idleRefreshTimes") < 3;
}