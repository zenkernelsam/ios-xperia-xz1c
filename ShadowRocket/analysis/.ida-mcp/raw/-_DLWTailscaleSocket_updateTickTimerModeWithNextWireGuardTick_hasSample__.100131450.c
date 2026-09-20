// -[DLWTailscaleSocket updateTickTimerModeWithNextWireGuardTick:hasSample:] @ 0x100131450
void __cdecl -[DLWTailscaleSocket updateTickTimerModeWithNextWireGuardTick:hasSample:](
        DLWTailscaleSocket *self,
        SEL a2,
        unsigned __int64 a3,
        bool a4)
{
  DLWTailscaleSocket *v7; // x0
  tailscale_client *tc; // x0
  _BOOL4 v9; // w8
  double v10; // d8
  int v11; // w9
  double v12; // d0
  unsigned __int64 v13; // x0
  unsigned __int64 v14; // x21
  DLWDispatchTimer *v15; // x0
  DLWDispatchTimer *v16; // x19
  unsigned __int64 v17; // x2

  if ( -[DLWTailscaleSocket shouldUseFastTick](self, "shouldUseFastTick") )
  {
    v7 = self;
LABEL_3:
    -[DLWTailscaleSocket scheduleTickTimerFast:immediate:](v7, "scheduleTickTimerFast:immediate:");
    return;
  }
  tc = self->_tc;
  if ( tc )
    v9 = (unsigned int)tailscale_client_get_state(tc) - 4 < 3;
  else
    v9 = 0;
  v10 = 0.0;
  if ( self->_lowPowerMode
    && (v11 = atomic_load((unsigned __int8 *)&self->_initialNetmapReady), (v11 & v9 & 1) != 0)
    && !-[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic")
    && (-[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge"), v10 = 30.0 - v12, 30.0 - v12 <= 0.0) )
  {
    -[DLWTailscaleSocket enterOnDemandIdle](self, "enterOnDemandIdle");
  }
  else
  {
    if ( !a4 )
      a3 = -[DLWTailscaleSocket nextWireGuardTickTime](self, "nextWireGuardTickTime");
    if ( v10 <= 0.0
      || a3 - 1 > 0xFFFFFFFFFFFFFFFDLL
      || (v13 = wireguard_sys_now_ns(), a3 <= v13)
      || (v14 = (unsigned __int64)(v10 * 1000000000.0), a3 - v13 <= v14) )
    {
      if ( !-[DLWTailscaleSocket scheduleNextWireGuardTickIfNeededWithNext:](
              self,
              "scheduleNextWireGuardTickIfNeededWithNext:",
              a3) )
      {
        if ( -[DLWTailscaleSocket shouldDriveClientTickWithNext:](self, "shouldDriveClientTickWithNext:", a3) )
        {
          v7 = self;
          goto LABEL_3;
        }
        if ( -[DLWTailscaleSocket usesDemandTickScheduling](self, "usesDemandTickScheduling") )
          -[DLWTailscaleSocket parkTickTimerPreservingUDP](self, "parkTickTimerPreservingUDP");
        else
          -[DLWTailscaleSocket parkTickTimer](self, "parkTickTimer");
      }
    }
    else
    {
      self->_tickFastMode = 0;
      self->_tickTimerParked = 0;
      self->_tickWireGuardDeadlineMode = 1;
      v15 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
      v16 = v15;
      if ( v14 <= 1 )
        v17 = 1;
      else
        v17 = (unsigned __int64)(v10 * 1000000000.0);
      -[DLWDispatchTimer startAfterAdaptive:](v15, "startAfterAdaptive:", v17);
      objc_release(v16);
    }
  }
}
