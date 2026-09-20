// -[DLWTailscaleSocket processDeferredMapRequestIfNeeded] @ 0x100135d8c
void __cdecl -[DLWTailscaleSocket processDeferredMapRequestIfNeeded](DLWTailscaleSocket *self, SEL a2)
{
  __int64 v3; // x0
  __int64 v4; // x20
  DLWLogger *v5; // x21

  if ( (self->_pendingResolvedExitMapRequest || self->_pendingEndpointMapRequest) && self->_h2Session )
  {
    self->_pendingResolvedExitMapRequest = 0;
    self->_pendingEndpointMapRequest = 0;
    if ( self->_mapStream.stream_id < 1 )
    {
      self->_mapSent = 0;
      self->_mapUpdateRequestInFlight = self->_mapPhase == 2;
      -[DLWTailscaleSocket sendMapRequest](self, "sendMapRequest");
    }
    else
    {
      self->_waitingForMapStreamCloseForReselect = 1;
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
      v3 = nghttp2_submit_rst_stream(self->_h2Session, 0, (unsigned int)self->_mapStream.stream_id, 8);
      if ( (_DWORD)v3 )
      {
        if ( byte_100804E10 == 1 )
        {
          v4 = v3;
          v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
          -[DLWLogger log:format:](
            v5,
            "log:format:",
            0,
            CFSTR("tailscale: failed to cancel map stream: %s"),
            nghttp2_strerror(v4));
          objc_release(v5);
        }
        -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", CFSTR("map stream cancellation failed"));
      }
      else
      {
        -[DLWTailscaleSocket flushHTTP2Outbound](self, "flushHTTP2Outbound");
      }
    }
  }
}
