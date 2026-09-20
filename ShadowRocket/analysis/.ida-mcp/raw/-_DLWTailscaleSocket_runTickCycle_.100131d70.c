// -[DLWTailscaleSocket runTickCycle] @ 0x100131d70
void __cdecl -[DLWTailscaleSocket runTickCycle](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int64 v3; // x20
  unsigned int v4; // w21

  if ( !self->_tc )
    goto LABEL_7;
  v3 = -[DLWTailscaleSocket nextWireGuardTickTime](self, "nextWireGuardTickTime");
  v4 = -[DLWTailscaleSocket shouldDriveClientTickWithNext:](self, "shouldDriveClientTickWithNext:", v3);
  if ( v4 )
    tailscale_client_tick(self->_tc);
  -[DLWTailscaleSocket checkControlPlaneFreshness](self, "checkControlPlaneFreshness");
  -[DLWTailscaleSocket handleAdvertisedEndpointUpdateIfNeeded](self, "handleAdvertisedEndpointUpdateIfNeeded");
  -[DLWTailscaleSocket processDeferredMapRequestIfNeeded](self, "processDeferredMapRequestIfNeeded");
  if ( -[DLWTailscaleSocket shouldRetryPendingPackets](self, "shouldRetryPendingPackets") )
  {
    -[DLWTailscaleSocket sendPendingPackets](self, "sendPendingPackets");
LABEL_7:
    -[DLWTailscaleSocket updateTickTimerMode](self, "updateTickTimerMode");
    return;
  }
  if ( v4 )
    goto LABEL_7;
  -[DLWTailscaleSocket updateTickTimerModeWithNextWireGuardTick:hasSample:](
    self,
    "updateTickTimerModeWithNextWireGuardTick:hasSample:",
    v3,
    1);
}
