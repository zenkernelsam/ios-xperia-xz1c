// -[DLWTailscaleSocket parkTickTimerPreservingUDP] @ 0x1001312ac
void __cdecl -[DLWTailscaleSocket parkTickTimerPreservingUDP](DLWTailscaleSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  unsigned __int8 v4; // w8
  DLWDispatchTimer *v5; // x19
  double v6; // d0
  double v7; // d8

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
  objc_release(v3);
  if ( v3 )
  {
    self->_tickFastMode = 0;
    self->_tickTimerParked = 1;
    self->_tickWireGuardDeadlineMode = 0;
    -[DLWTailscaleSocket updateControlWatchdogTimer](self, "updateControlWatchdogTimer");
    if ( !self->_lowPowerMode
      || self->_onDemandIdle
      || (v4 = atomic_load((unsigned __int8 *)&self->_initialNetmapReady), (v4 & 1) == 0)
      || -[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
      -[DLWDispatchTimer startAtForever](v5, "startAtForever");
LABEL_7:
      objc_release(v5);
      return;
    }
    -[DLWTailscaleSocket demandTunnelIdleAge](self, "demandTunnelIdleAge");
    v7 = 30.0 - v6;
    if ( 30.0 - v6 > 0.0 )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
      -[DLWDispatchTimer startAfterAdaptive:](v5, "startAfterAdaptive:", (unsigned __int64)(v7 * 1000000000.0));
      goto LABEL_7;
    }
    -[DLWTailscaleSocket enterOnDemandIdle](self, "enterOnDemandIdle");
  }
}
