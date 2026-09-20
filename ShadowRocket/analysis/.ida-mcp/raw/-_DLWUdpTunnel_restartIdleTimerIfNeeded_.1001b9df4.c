// -[DLWUdpTunnel restartIdleTimerIfNeeded] @ 0x1001b9df4 size=0x24
void __cdecl -[DLWUdpTunnel restartIdleTimerIfNeeded](DLWUdpTunnel *self, SEL a2)
{
  -[DLWUdpTunnel stopIdleTimer](self, "stopIdleTimer");
  -[DLWUdpTunnel startIdleTimerIfNeeded](self, "startIdleTimerIfNeeded");
}