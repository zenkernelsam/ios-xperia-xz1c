// -[DLWTailscaleSocket shouldUseFastTick] @ 0x100131af0
bool __cdecl -[DLWTailscaleSocket shouldUseFastTick](DLWTailscaleSocket *self, SEL a2)
{
  unsigned int v3; // w19
  NSString *v4; // x20

  if ( !self->_tc )
    goto LABEL_15;
  if ( self->_pendingResolvedExitMapRequest
    || self->_pendingEndpointMapRequest
    || self->_waitingForMapStreamCloseForReselect
    || self->_hasPendingRawPackets
    || -[NSMutableArray count](self->_onDemandPackets, "count")
    || -[NSMutableArray count](self->_onDemandRequests, "count") )
  {
    LOBYTE(v3) = 1;
    return v3;
  }
  if ( self->_lowPowerMode && !-[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic") )
  {
LABEL_15:
    LOBYTE(v3) = 0;
    return v3;
  }
  v4 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket exitNode](self, "exitNode"));
  if ( (-[NSString length](v4, "length") || -[DLWTailscaleSocket hasExitNodeRouting](self, "hasExitNodeRouting"))
    && self->_networkConfigured )
  {
    v3 = !-[DLWTailscaleSocket wireGuardSessionReady](self, "wireGuardSessionReady");
  }
  else
  {
    LOBYTE(v3) = 0;
  }
  objc_release(v4);
  return v3;
}
