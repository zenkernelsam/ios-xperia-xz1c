// -[DLWTailscaleSocket leaveOnDemandIdleWithReason:] @ 0x100131a18
void __cdecl -[DLWTailscaleSocket leaveOnDemandIdleWithReason:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x20
  DLWLogger *v5; // x21

  v4 = objc_retain(a3);
  if ( self->_onDemandIdle )
  {
    self->_onDemandIdle = 0;
    if ( byte_100804E10 == 1 )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v5, "log:format:", 2, CFSTR("tailscale: leave on-demand idle for %@"), v4);
      objc_release(v5);
    }
    if ( self->_sessionStarted && self->_tc )
    {
      -[DLWTailscaleSocket prepareUDPTransportForCurrentNetwork](self, "prepareUDPTransportForCurrentNetwork");
      -[DLWTailscaleSocket resumeDeferredControlReconnectIfNeeded](self, "resumeDeferredControlReconnectIfNeeded");
      -[DLWTailscaleSocket requestFastTick](self, "requestFastTick");
    }
  }
  objc_release(v4);
}
