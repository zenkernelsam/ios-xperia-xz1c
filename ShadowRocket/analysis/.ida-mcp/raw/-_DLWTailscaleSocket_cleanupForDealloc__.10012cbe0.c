// -[DLWTailscaleSocket cleanupForDealloc:] @ 0x10012cbe0
void __cdecl -[DLWTailscaleSocket cleanupForDealloc:](DLWTailscaleSocket *self, SEL a2, bool a3)
{
  unsigned __int64 *p_sessionGeneration; // x8
  unsigned __int64 v5; // x9
  NSString *resolvedExitNodeID; // x0
  NSMutableData *udpReadBuffer; // x0
  NSString *authURL; // x0
  NSString *registerFollowupURL; // x0
  DLWDispatchTimer *v10; // x20
  DLWDispatchTimer *v11; // x20
  DLWDispatchTimer *v12; // x20
  DLWDispatchTimer *v13; // x20
  nghttp2_session *h2Session; // x0
  NSString *pendingCloseReasonAfterH2; // x0
  DLWTailscaleTCPConnection *controlConnection; // x0
  DLWTailscaleTCPConnection *v17; // x0
  NSMutableDictionary *v18; // x21
  void *v19; // x20
  void *v20; // x0
  void *v21; // x21
  __int64 v22; // x22
  void *v23; // x23
  NSMutableDictionary *v24; // x20
  __int128 v25; // [xsp+0h] [xbp-100h] BYREF
  __int128 v26; // [xsp+10h] [xbp-F0h]
  __int128 v27; // [xsp+20h] [xbp-E0h]
  __int128 v28; // [xsp+30h] [xbp-D0h]
  _BYTE v29[128]; // [xsp+48h] [xbp-B8h] BYREF

  if ( !self->_sessionDealloc )
  {
    if ( a3 )
      self->_sessionDealloc = 1;
    p_sessionGeneration = &self->_sessionGeneration;
    do
      v5 = __ldaxr(p_sessionGeneration);
    while ( __stlxr(v5 + 1, p_sessionGeneration) );
    self->_sessionStarted = 0;
    self->_networkConfigured = 0;
    atomic_store(0, (unsigned __int8 *)&self->_sessionActive);
    atomic_store(0, (unsigned __int8 *)&self->_tailscaleRunning);
    atomic_store(0, (unsigned __int8 *)&self->_lwipRoutingReady);
    atomic_store(0, (unsigned __int8 *)&self->_exitNodeRoutingReady);
    atomic_store(0, (unsigned __int8 *)&self->_initialNetmapReady);
    atomic_store(0, (unsigned __int8 *)&self->_routeSelectionReady);
    resolvedExitNodeID = self->_resolvedExitNodeID;
    self->_resolvedExitNodeID = 0;
    objc_release(resolvedExitNodeID);
    -[DLWTailscaleSocket setMagicDNSRecords:](self, "setMagicDNSRecords:", __NSDictionary0__);
    -[DLWTailscaleSocket clearSubnetRouteSnapshots](self, "clearSubnetRouteSnapshots");
    self->_controlHTTPUpgraded = 0;
    self->_earlyPayloadHandled = 0;
    self->_h2Started = 0;
    self->_registerSent = 0;
    self->_mapSent = 0;
    self->_selfAdvertised = 0;
    self->_pendingResolvedExitMapRequest = 0;
    self->_pendingEndpointMapRequest = 0;
    self->_mapUpdateRequestInFlight = 0;
    self->_waitingForMapStreamCloseForReselect = 0;
    self->_controlReconnectScheduled = 0;
    self->_controlReconnectAttempts = 0;
    self->_controlReconnectDeferredForIdle = 0;
    self->_lastControlActivityTime = 0.0;
    self->_hasWGConfig = 0;
    self->_preferredDERP = 0;
    self->_hasPendingTailnetDNS = 0;
    self->_hasPendingRawPackets = 0;
    self->_tickFastMode = 0;
    self->_tickTimerParked = 0;
    self->_tickWireGuardDeadlineMode = 0;
    self->_lastTickActivityTime = 0.0;
    self->_demandIdleBaselineTime = 0.0;
    self->_lastDemandTunnelTrafficTime = 0.0;
    self->_controlWatchdogDeferredForIdle = 0;
    self->_controlWatchdogActiveLogged = 0;
    self->_localEndpointsReady = 0;
    self->_onDemandIdle = 0;
    self->_routeRefreshRequired = 0;
    self->_onDemandRouteSnapshotActive = 0;
    udpReadBuffer = self->_udpReadBuffer;
    self->_udpReadBuffer = 0;
    objc_release(udpReadBuffer);
    self->_mapPhase = 0;
    authURL = self->_authURL;
    self->_authURL = 0;
    objc_release(authURL);
    registerFollowupURL = self->_registerFollowupURL;
    self->_registerFollowupURL = 0;
    objc_release(registerFollowupURL);
    -[DLWTailscaleSocket clearPendingNodeKeyRotation](self, "clearPendingNodeKeyRotation");
    bzero(&self->_wgConfig, 0x19C38u);
    -[DLWLowSocket clearLwipTCPFlows](self, "clearLwipTCPFlows");
    -[DLWTailscaleSocket resetOnDemandPackets](self, "resetOnDemandPackets");
    -[DLWTailscaleSocket resetOnDemandRequests](self, "resetOnDemandRequests");
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
    -[DLWDispatchTimer stop](v10, "stop");
    objc_release(v10);
    -[DLWTailscaleSocket setTickTimer:](self, "setTickTimer:", 0);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlReconnectTimer](self, "controlReconnectTimer"));
    -[DLWDispatchTimer stop](v11, "stop");
    objc_release(v11);
    -[DLWTailscaleSocket setControlReconnectTimer:](self, "setControlReconnectTimer:", 0);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlWatchdogTimer](self, "controlWatchdogTimer"));
    -[DLWDispatchTimer stop](v12, "stop");
    objc_release(v12);
    -[DLWTailscaleSocket setControlWatchdogTimer:](self, "setControlWatchdogTimer:", 0);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket registerFollowupTimer](self, "registerFollowupTimer"));
    -[DLWDispatchTimer stop](v13, "stop");
    objc_release(v13);
    -[DLWTailscaleSocket setRegisterFollowupTimer:](self, "setRegisterFollowupTimer:", 0);
    h2Session = self->_h2Session;
    if ( h2Session )
    {
      nghttp2_session_del((__int64)h2Session);
      self->_h2Session = 0;
    }
    self->_h2SessionCallDepth = 0;
    self->_pendingCloseAfterH2 = 0;
    self->_pendingControlReconnectAfterH2 = 0;
    pendingCloseReasonAfterH2 = self->_pendingCloseReasonAfterH2;
    self->_pendingCloseReasonAfterH2 = 0;
    objc_release(pendingCloseReasonAfterH2);
    sub_10012D188(&self->_registerStream);
    sub_10012D188(&self->_mapStream);
    self->_registerStream.kind = 1;
    self->_mapStream.kind = 2;
    -[NSMutableData setLength:](self->_controlHTTPBuffer, "setLength:", 0);
    -[NSMutableData setLength:](self->_controlPlaintextBuffer, "setLength:", 0);
    -[DLWTailscaleSocket closeUDPSocket](self, "closeUDPSocket");
    controlConnection = self->_controlConnection;
    if ( controlConnection )
    {
      -[DLWTailscaleTCPConnection setDelegate:](controlConnection, "setDelegate:", 0);
      -[DLWTailscaleTCPConnection close](self->_controlConnection, "close");
      v17 = self->_controlConnection;
      self->_controlConnection = 0;
      objc_release(v17);
    }
    v27 = 0u;
    v28 = 0u;
    v25 = 0u;
    v26 = 0u;
    v18 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections", 0));
    v19 = objc_retainAutoreleasedReturnValue(-[NSMutableDictionary allValues](v18, "allValues"));
    objc_release(v18);
    v20 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v25, v29, 16);
    if ( v20 )
    {
      v21 = v20;
      v22 = *(_QWORD *)v26;
      do
      {
        v23 = 0;
        do
        {
          if ( *(_QWORD *)v26 != v22 )
            objc_enumerationMutation(v19);
          objc_msgSend(*(id *)(*((_QWORD *)&v25 + 1) + 8LL * (_QWORD)v23), "close");
          v23 = (char *)v23 + 1;
        }
        while ( v21 != v23 );
        v21 = objc_msgSend(v19, "countByEnumeratingWithState:objects:count:", &v25, v29, 16);
      }
      while ( v21 );
    }
    objc_release(v19);
    v24 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tcpConnections](self, "tcpConnections"));
    -[NSMutableDictionary removeAllObjects](v24, "removeAllObjects");
    objc_release(v24);
    if ( self->_tc )
    {
      tailscale_client_stop();
      tailscale_client_free(self->_tc);
      self->_tc = 0;
    }
  }
}
