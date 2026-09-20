// -[DLWTailscaleSocket noteDemandTunnelTrafficActivity] @ 0x100130dd4 size=0x4c
void __cdecl -[DLWTailscaleSocket noteDemandTunnelTrafficActivity](DLWTailscaleSocket *self, SEL a2)
{
  if ( -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling") )
  {
    self->_lastDemandTunnelTrafficTime = CFAbsoluteTimeGetCurrent();
    -[DLWTailscaleSocket leaveOnDemandIdleWithReason:](self, "leaveOnDemandIdleWithReason:", CFSTR("traffic"));
  }
}