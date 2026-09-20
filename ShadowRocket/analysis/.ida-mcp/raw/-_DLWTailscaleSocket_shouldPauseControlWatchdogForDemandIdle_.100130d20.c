// -[DLWTailscaleSocket shouldPauseControlWatchdogForDemandIdle] @ 0x100130d20
bool __cdecl -[DLWTailscaleSocket shouldPauseControlWatchdogForDemandIdle](DLWTailscaleSocket *self, SEL a2)
{
  _BOOL4 v2; // w0
  double v4; // d0

  if ( self->_onDemandIdle )
  {
    LOBYTE(v2) = 1;
  }
  else
  {
    v2 = -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling");
    if ( v2 )
    {
      if ( -[DLWTailscaleSocket shouldUseFastTick](self, "shouldUseFastTick") )
      {
        LOBYTE(v2) = 0;
      }
      else
      {
        -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
        LOBYTE(v2) = v4 >= 30.0;
      }
    }
  }
  return v2;
}
