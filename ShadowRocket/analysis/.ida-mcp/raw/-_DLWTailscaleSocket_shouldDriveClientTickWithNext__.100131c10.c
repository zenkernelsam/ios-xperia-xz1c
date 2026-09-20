// -[DLWTailscaleSocket shouldDriveClientTickWithNext:] @ 0x100131c10
bool __cdecl -[DLWTailscaleSocket shouldDriveClientTickWithNext:](
        DLWTailscaleSocket *self,
        SEL a2,
        unsigned __int64 a3)
{
  _BOOL4 v5; // w0
  NSString *v6; // x20
  unsigned __int8 v7; // w21
  unsigned int state; // w20
  double lastTickActivityTime; // d8

  if ( !self->_tc )
    goto LABEL_22;
  if ( -[DLWTailscaleSocket shouldUseFastTick](self, "shouldUseFastTick")
    || -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling")
    && -[DLWTailscaleSocket wireGuardTickDueForNext:](self, "wireGuardTickDueForNext:", a3) )
  {
    goto LABEL_3;
  }
  v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
  if ( (-[NSString length](v6, "length") || -[DLWTailscaleSocket hasExitNodeRouting](self, "hasExitNodeRouting"))
    && self->_networkConfigured )
  {
    v7 = -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling");
    objc_release(v6);
    if ( (v7 & 1) == 0 )
      goto LABEL_3;
  }
  else
  {
    objc_release(v6);
  }
  state = tailscale_client_get_state(self->_tc);
  LOBYTE(v5) = 1;
  if ( state > 5 || ((1 << state) & 0x2A) == 0 )
  {
    if ( -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling") )
    {
      if ( state != 4 )
      {
        v5 = -[DLWTailscaleSocket wireGuardSessionReady](self, "wireGuardSessionReady");
        if ( !v5 )
          return v5;
      }
      lastTickActivityTime = self->_lastTickActivityTime;
      if ( lastTickActivityTime > 0.0 )
      {
        LOBYTE(v5) = CFAbsoluteTimeGetCurrent() - lastTickActivityTime < 30.0;
        return v5;
      }
LABEL_22:
      LOBYTE(v5) = 0;
      return v5;
    }
    if ( state != 4 )
    {
      LOBYTE(v5) = -[DLWTailscaleSocket wireGuardSessionReady](self, "wireGuardSessionReady");
      return v5;
    }
LABEL_3:
    LOBYTE(v5) = 1;
  }
  return v5;
}
