// -[DLWTailscaleSocket resumeDeferredControlReconnectIfNeeded] @ 0x1001331e4
void __cdecl -[DLWTailscaleSocket resumeDeferredControlReconnectIfNeeded](DLWTailscaleSocket *self, SEL a2)
{
  DLWLogger *v3; // x20

  if ( self->_controlReconnectDeferredForIdle && self->_sessionStarted && !self->_sessionDealloc && self->_tc )
  {
    self->_controlReconnectDeferredForIdle = 0;
    if ( byte_100804E10 == 1 )
    {
      v3 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v3,
        "log:format:",
        2,
        CFSTR("tailscale: resume deferred control reconnect after iOS idle"));
      objc_release(v3);
    }
    -[DLWTailscaleSocket restartControlPlane](self, "restartControlPlane");
  }
}
