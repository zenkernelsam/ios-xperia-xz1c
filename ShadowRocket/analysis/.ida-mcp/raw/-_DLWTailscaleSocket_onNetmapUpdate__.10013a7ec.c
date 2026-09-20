// -[DLWTailscaleSocket onNetmapUpdate:] @ 0x10013a7ec
void __cdecl -[DLWTailscaleSocket onNetmapUpdate:](
        DLWTailscaleSocket *self,
        SEL a2,
        const $49CAC6AA9F3CBD25D844FF5F21500FCD *a3)
{
  DLWDispatchTimer *v5; // x21
  unsigned __int8 v6; // w8
  DLWLogger *v7; // x21
  __int64 var10; // x21

  if ( a3 && self->_tc )
  {
    -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    self->_controlReconnectAttempts = 0;
    self->_controlReconnectScheduled = 0;
    v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlReconnectTimer](self, "controlReconnectTimer"));
    -[DLWDispatchTimer startAtForever](v5, "startAtForever");
    objc_release(v5);
    -[DLWTailscaleSocket updateSubnetRouteSnapshotWithNetmap:](self, "updateSubnetRouteSnapshotWithNetmap:", a3);
    -[DLWTailscaleSocket refreshMagicDNSRecordsWithNetmap:](self, "refreshMagicDNSRecordsWithNetmap:", a3);
    -[DLWTailscaleSocket setupNetworkWithNetmap:](self, "setupNetworkWithNetmap:", a3);
    -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork](self, "prepareUDPTransportForCurrentNetwork");
    if ( self->_networkConfigured )
    {
      v6 = atomic_load((unsigned __int8 *)&self->_initialNetmapReady);
      if ( (v6 & 1) == 0 )
      {
        atomic_store(1u, (unsigned __int8 *)&self->_initialNetmapReady);
        if ( self->_lowPowerMode )
        {
          self->_onDemandRouteSnapshotActive = 1;
          -[DLWTailscaleSocket updateRouteSelectionReady](self, "updateRouteSelectionReady");
        }
        self->_demandIdleBaselineTime = CFAbsoluteTimeGetCurrent();
        self->_lastDemandTunnelTrafficTime = 0.0;
        if ( byte_100804E10 == 1 )
        {
          v7 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](v7, "log:format:", 2, CFSTR("tailscale: initial network sync completed"));
          objc_release(v7);
        }
      }
    }
    var10 = a3->var0.var10;
    if ( a3->var0.var10
      || (var10 = -[DLWTailscaleSocket preferredDERPRegionWithNetmap:](self, "preferredDERPRegionWithNetmap:", a3),
          (_DWORD)var10) )
    {
      if ( !self->_lowPowerMode || -[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic") )
      {
        if ( !self->_preferredDERP )
          self->_preferredDERP = var10;
        tailscale_client_connect_derp_region(self->_tc, var10);
      }
    }
    if ( -[DLWTailscaleSocket selectExitNodeIfNeededWithNetmap:](self, "selectExitNodeIfNeededWithNetmap:", a3)
      && self->_mapPhase == 2 )
    {
      self->_pendingResolvedExitMapRequest = 1;
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
    if ( self->_routeRefreshRequired && self->_networkConfigured )
    {
      self->_routeRefreshRequired = 0;
      -[DLWTailscaleSocket revalidateOnDemandPackets](self, "revalidateOnDemandPackets");
      -[DLWTailscaleSocket releaseOnDemandRequests](self, "releaseOnDemandRequests");
      -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
    }
    if ( -[DLWTailscaleSocket hasExitNodeRouting](self, "hasExitNodeRouting")
      && (!self->_lowPowerMode || -[DLWTailscaleSocket hasPendingDemandTraffic](self, "hasPendingDemandTraffic")) )
    {
      -[DLWTailscaleSocket ensureExitNodeTunnel](self, "ensureExitNodeTunnel");
    }
    if ( (unsigned int)tailscale_client_get_state(self->_tc) == 4 )
    {
      if ( -[DLWTailscaleSocket shouldRetryPendingPackets](self, "shouldRetryPendingPackets") )
        -[DLWTailscaleSocket sendPendingPackets](self, "sendPendingPackets");
    }
    -[DLWTailscaleSocket updateTickTimerMode](self, "updateTickTimerMode");
  }
}
