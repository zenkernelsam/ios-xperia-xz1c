// -[DLWTailscaleSocket shouldDeferControlReconnectForDemandIdle] @ 0x100130d84
bool __cdecl -[DLWTailscaleSocket shouldDeferControlReconnectForDemandIdle](DLWTailscaleSocket *self, SEL a2)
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
      -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
      LOBYTE(v2) = v4 >= 30.0;
    }
  }
  return v2;
}
