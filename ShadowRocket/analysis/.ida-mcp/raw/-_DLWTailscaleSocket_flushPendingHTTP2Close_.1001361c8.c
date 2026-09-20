// -[DLWTailscaleSocket flushPendingHTTP2Close] @ 0x1001361c8
void __cdecl -[DLWTailscaleSocket flushPendingHTTP2Close](DLWTailscaleSocket *self, SEL a2)
{
  NSString *pendingCloseReasonAfterH2; // x0
  _BOOL4 pendingControlReconnectAfterH2; // w22
  NSString *v5; // x21
  __CFString *v6; // x20
  const __CFString *v7; // x2

  if ( !self->_h2SessionCallDepth )
  {
    pendingCloseReasonAfterH2 = self->_pendingCloseReasonAfterH2;
    pendingControlReconnectAfterH2 = self->_pendingControlReconnectAfterH2;
    self->_pendingCloseAfterH2 = 0;
    self->_pendingControlReconnectAfterH2 = 0;
    v5 = self->_pendingCloseReasonAfterH2;
    self->_pendingCloseReasonAfterH2 = 0;
    v6 = objc_retain(pendingCloseReasonAfterH2);
    objc_release(v5);
    if ( v6 )
      v7 = v6;
    else
      v7 = CFSTR("deferred control HTTP/2 close");
    if ( pendingControlReconnectAfterH2 )
      -[DLWTailscaleSocket closeControlPlaneAndScheduleReconnectWithReason:](
        self,
        "closeControlPlaneAndScheduleReconnectWithReason:",
        v7);
    else
      -[DLWTailscaleSocket closeWithReason:](self, "closeWithReason:", v7);
    objc_release(v6);
  }
}
