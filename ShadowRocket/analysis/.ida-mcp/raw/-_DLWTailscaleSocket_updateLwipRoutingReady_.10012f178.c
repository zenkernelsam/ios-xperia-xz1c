// -[DLWTailscaleSocket updateLwipRoutingReady] @ 0x10012f178
void __cdecl -[DLWTailscaleSocket updateLwipRoutingReady](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int8 v3; // w8

  if ( self->_networkConfigured
    && self->_localEndpointsReady
    && -[DLWTailscaleSocket hasUDPTransportForCurrentNetwork](self, "hasUDPTransportForCurrentNetwork")
    && self->_tc )
  {
    v3 = atomic_load((unsigned __int8 *)&self->_tailscaleRunning);
    atomic_store(v3 & 1, (unsigned __int8 *)&self->_lwipRoutingReady);
    if ( (v3 & 1) != 0 && !self->_lowPowerMode && !self->_routeRefreshRequired )
      self->_onDemandRouteSnapshotActive = 0;
  }
  else
  {
    atomic_store(0, (unsigned __int8 *)&self->_lwipRoutingReady);
  }
  -[DLWTailscaleSocket updateRouteSelectionReady](self, "updateRouteSelectionReady");
}
