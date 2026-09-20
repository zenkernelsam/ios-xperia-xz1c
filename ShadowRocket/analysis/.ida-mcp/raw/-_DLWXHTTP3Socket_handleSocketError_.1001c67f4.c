// -[DLWXHTTP3Socket handleSocketError] @ 0x1001c67f4
void __cdecl -[DLWXHTTP3Socket handleSocketError](DLWXHTTP3Socket *self, SEL a2)
{
  int lastError; // w0
  DLWLogger *v4; // x20
  NSString *v5; // x21
  DLWDispatchUDPSocket *v6; // x20
  DLWDispatchUDPSocket *v7; // x20
  DLWDispatchUDPSocket *v8; // x19

  lastError = self->lastError;
  if ( lastError == 55 || lastError == 35 )
  {
    if ( byte_100804E10 == 1 )
    {
      v4 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v5 = objc_retainAutoreleasedReturnValue(-[DLWXHTTPSocket sessionId](self, "sessionId"));
      -[DLWLogger log:format:](
        v4,
        "log:format:",
        3,
        CFSTR("xhttp h3 session <%@> sendmsg error => %s"),
        v5,
        strerror(self->lastError));
      objc_release(v5);
      objc_release(v4);
    }
    self->lastError = 0;
    self->flags |= 0x20u;
    -[DLWXHTTP3Socket updateFlushTimer](self, "updateFlushTimer");
    v6 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWDispatchUDPSocket setCanAcceptBytes:](v6, "setCanAcceptBytes:", 0);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWDispatchUDPSocket suspendWriteSource](v7, "suspendWriteSource");
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWXHTTP3Socket socket](self, "socket"));
    -[DLWDispatchUDPSocket resumeReadSource](v8, "resumeReadSource");
    objc_release(v8);
  }
  else
  {
    -[DLWXHTTPSocket closeWithReason:](
      self,
      "closeWithReason:",
      CFSTR("sendmsg returned error: %s"),
      strerror(lastError));
  }
}
