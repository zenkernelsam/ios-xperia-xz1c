// -[DLWTailscaleSocket parkTickTimer] @ 0x1001311e4
void __cdecl -[DLWTailscaleSocket parkTickTimer](DLWTailscaleSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x0
  bool tickTimerParked; // w21
  DLWDispatchTimer *v5; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
  if ( v3 )
  {
    tickTimerParked = self->_tickTimerParked;
    objc_release(v3);
    if ( !tickTimerParked )
    {
      self->_tickFastMode = 0;
      self->_tickTimerParked = 1;
      self->_tickWireGuardDeadlineMode = 0;
      -[DLWTailscaleSocket closeUDPSocket](self, "closeUDPSocket");
      if ( self->_pendingEndpointMapRequest )
      {
        -[DLWTailscaleSocket scheduleTickTimerFast:immediate:](self, "scheduleTickTimerFast:immediate:", 1, 1);
      }
      else
      {
        v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
        -[DLWDispatchTimer startAtForever](v5, "startAtForever");
        objc_release(v5);
      }
    }
  }
}
