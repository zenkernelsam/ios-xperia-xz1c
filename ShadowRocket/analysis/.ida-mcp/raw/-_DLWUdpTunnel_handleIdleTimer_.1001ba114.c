// -[DLWUdpTunnel handleIdleTimer] @ 0x1001ba114 size=0x2c
void __cdecl -[DLWUdpTunnel handleIdleTimer](DLWUdpTunnel *self, SEL a2)
{
  -[DLWUdpTunnel stopIdleTimer](self, "stopIdleTimer");
  -[DLWUdpTunnel closeIdleSockets](self, "closeIdleSockets");
  -[DLWUdpTunnel startIdleTimerIfNeeded](self, "startIdleTimerIfNeeded");
}