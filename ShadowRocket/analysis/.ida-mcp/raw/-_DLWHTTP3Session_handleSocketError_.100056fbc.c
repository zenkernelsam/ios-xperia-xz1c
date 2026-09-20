// -[DLWHTTP3Session handleSocketError] @ 0x100056fbc size=0x130
void __cdecl -[DLWHTTP3Session handleSocketError](DLWHTTP3Session *self, SEL a2)
{
  int lastError; // w0
  DLWLogger *v4; // x20
  NSString *v5; // x21
  DLWDispatchUDPSocket *v6; // x20
  DLWDispatchUDPSocket *v7; // x19

  lastError = self->lastError;
  if ( lastError == 55 || lastError == 35 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v4,
        "log:format:",
        3,
        CFSTR("http3 session <%@> sendmsg error => %s"),
        v5,
        strerror(self->lastError));
      objc_release(v5);
      objc_release(v4);
    }
    self->lastError = 0;
    -[DLWHTTP3Session updateFlushTimer](self, "updateFlushTimer");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    -[DLWDispatchUDPSocket setCanAcceptBytes:](v6, "setCanAcceptBytes:", 0);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWHTTP3Session socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeWriteSource](v7, "resumeWriteSource");
    objc_release(v7);
  }
  else
  {
    -[DLWHTTPSession closeWithReason:](
      self,
      "closeWithReason:",
      CFSTR("sendmsg returned error: %s"),
      strerror(lastError));
  }
}