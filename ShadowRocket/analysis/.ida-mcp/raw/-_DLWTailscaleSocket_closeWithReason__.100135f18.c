// -[DLWTailscaleSocket closeWithReason:] @ 0x100135f18
void __cdecl -[DLWTailscaleSocket closeWithReason:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  DLWLogger *v5; // x21
  NSString *v6; // x22
  NSString *v7; // x0
  NSString *pendingCloseReasonAfterH2; // x8

  v4 = objc_retain(a3);
  if ( byte_100804E10 == 1 )
  {
    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v6 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket uuid](self, "uuid"));
    -[DLWLogger log:format:](v5, "log:format:", 3, CFSTR("tailscale <%@> close reason => %@"), v6, v4);
    objc_release(v6);
    objc_release(v5);
  }
  if ( self->_h2SessionCallDepth )
  {
    self->_pendingCloseAfterH2 = 1;
    self->_pendingControlReconnectAfterH2 = 0;
    v7 = (NSString *)objc_msgSend(v4, "copy");
    pendingCloseReasonAfterH2 = self->_pendingCloseReasonAfterH2;
    self->_pendingCloseReasonAfterH2 = v7;
    objc_release(pendingCloseReasonAfterH2);
  }
  else
  {
    -[DLWTailscaleSocket closeAndResetPackets](self, "closeAndResetPackets");
  }
  objc_release(v4);
}
