// -[DLWTailscaleSocket isControlPlaneActiveOnQueue] @ 0x100131eb8
bool __cdecl -[DLWTailscaleSocket isControlPlaneActiveOnQueue](DLWTailscaleSocket *self, SEL a2)
{
  double lastControlActivityTime; // d8

  if ( !self->_controlConnection )
    return 0;
  if ( !self->_controlHTTPUpgraded )
    return 0;
  if ( !self->_h2Session )
    return 0;
  if ( self->_mapStream.stream_id < 1 )
    return 0;
  if ( self->_mapPhase != 2 )
    return 0;
  if ( !self->_mapSent )
    return 0;
  if ( self->_pendingCloseAfterH2 )
    return 0;
  lastControlActivityTime = self->_lastControlActivityTime;
  if ( lastControlActivityTime <= 0.0 )
    return 0;
  if ( fmax(CFAbsoluteTimeGetCurrent() - lastControlActivityTime, 0.0) <= 120.0 )
    return 1;
  return -[DLWTailscaleSocket shouldPauseControlWatchdogForDemandIdle](self, "shouldPauseControlWatchdogForDemandIdle");
}
