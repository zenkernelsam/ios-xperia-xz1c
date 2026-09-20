// -[DLWTailscaleSocket closeControlPlaneAndScheduleReconnectWithReason:] @ 0x100136014
void __cdecl -[DLWTailscaleSocket closeControlPlaneAndScheduleReconnectWithReason:](
        DLWTailscaleSocket *self,
        SEL a2,
        id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22
  NSString *v7; // x0
  NSString *pendingCloseReasonAfterH2; // x8
  DLWTailscaleTCPConnection *controlConnection; // x0
  DLWTailscaleTCPConnection *v10; // x21

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tailscale <%@> control close reason => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  if ( self->_sessionStarted && !self->_sessionDealloc && self->_tc )
  {
    if ( self->_h2SessionCallDepth )
    {
      self->_pendingCloseAfterH2 = 1;
      self->_pendingControlReconnectAfterH2 = 1;
      v7 = (NSString *)objc_msgSend(v4, "copy");
      pendingCloseReasonAfterH2 = self->_pendingCloseReasonAfterH2;
      self->_pendingCloseReasonAfterH2 = v7;
      objc_release(pendingCloseReasonAfterH2);
    }
    else
    {
      controlConnection = self->_controlConnection;
      self->_controlConnection = 0;
      v10 = objc_retain(controlConnection);
      objc_release(v10);
      -[DLWTailscaleTCPConnection setDelegate:](v10, "setDelegate:", 0);
      -[DLWTailscaleTCPConnection close](v10, "close");
      objc_release(v10);
      -[DLWTailscaleSocket stopControlWatchdogTimer](self, "stopControlWatchdogTimer");
      -[DLWTailscaleSocket resetControlPlaneForReconnect](self, "resetControlPlaneForReconnect");
      -[DLWTailscaleSocket scheduleControlReconnect](self, "scheduleControlReconnect");
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
  }
  else
  {
    -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", v4);
  }
  objc_release(v4);
}
