// -[DLWTailscaleSocket resetControlPlaneForReconnect] @ 0x100133010
void __cdecl -[DLWTailscaleSocket resetControlPlaneForReconnect](DLWTailscaleSocket *self, SEL a2)
{
  NSString *registerFollowupURL; // x0
  nghttp2_session *h2Session; // x0
  NSString *pendingCloseReasonAfterH2; // x0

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
  self->_mapPhase = 0;
  self->_lastControlActivityTime = 0.0;
  self->_controlReconnectDeferredForIdle = 0;
  self->_controlWatchdogDeferredForIdle = 0;
  self->_controlWatchdogActiveLogged = 0;
  registerFollowupURL = self->_registerFollowupURL;
  self->_registerFollowupURL = 0;
  objc_release(registerFollowupURL);
  -[DLWTailscaleSocket clearPendingNodeKeyRotation](self, "clearPendingNodeKeyRotation");
  -[DLWTailscaleSocket stopControlWatchdogTimer](self, "stopControlWatchdogTimer");
  -[DLWTailscaleSocket stopRegisterFollowupTimer](self, "stopRegisterFollowupTimer");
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
  self->_registerStream.stream_id = -1;
  self->_mapStream.kind = 2;
  self->_mapStream.stream_id = -1;
  -[NSMutableData setLength:](self->_controlHTTPBuffer, "setLength:", 0);
  -[NSMutableData setLength:](self->_controlPlaintextBuffer, "setLength:", 0);
  atomic_store(0, (unsigned __int8 *)&self->_tailscaleRunning);
  -[DLWTailscaleSocket updateLwipRoutingReady](self, "updateLwipRoutingReady");
}
