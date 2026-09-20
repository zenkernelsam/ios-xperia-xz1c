// -[DLWTailscaleSocket demandTunnelIdleAge] @ 0x100130ea8 size=0x54
double __cdecl -[DLWTailscaleSocket demandTunnelIdleAge](DLWTailscaleSocket *self, SEL a2)
{
  double lastDemandTunnelTrafficTime; // d8
  double result; // d0

  lastDemandTunnelTrafficTime = self->_lastDemandTunnelTrafficTime;
  if ( lastDemandTunnelTrafficTime <= 0.0 )
    lastDemandTunnelTrafficTime = self->_demandIdleBaselineTime;
  result = 0.0;
  if ( lastDemandTunnelTrafficTime > 0.0 )
    return fmax(CFAbsoluteTimeGetCurrent() - lastDemandTunnelTrafficTime, 0.0);
  return result;
}