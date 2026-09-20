// -[DLWTailscaleSocket checkControlPlaneFreshness] @ 0x100131fb4
void __cdecl -[DLWTailscaleSocket checkControlPlaneFreshness](DLWTailscaleSocket *self, SEL a2)
{
  double lastControlActivityTime; // d8
  double v4; // d8
  DLWLogger *v5; // x20
  DLWLogger *v6; // x20

  if ( self->_tc )
  {
    if ( self->_sessionStarted && !self->_sessionDealloc )
    {
      if ( self->_controlConnection )
      {
        if ( self->_controlHTTPUpgraded && self->_mapPhase == 2 && self->_mapStream.stream_id >= 1 )
        {
          lastControlActivityTime = self->_lastControlActivityTime;
          if ( lastControlActivityTime > 0.0 )
          {
            v4 = fmax(CFAbsoluteTimeGetCurrent() - lastControlActivityTime, 0.0);
            if ( v4 > 120.0 )
            {
              if ( -[DLWTailscaleSocket shouldPauseControlWatchdogForDemandIdle](
                     self,
                     "shouldPauseControlWatchdogForDemandIdle") )
              {
                if ( !self->_controlWatchdogDeferredForIdle )
                {
                  if ( byte_100804E10 == 1 )
                  {
                    v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                    -[DLWLogger log:format:](
                      v5,
                      "log:format:",
                      2,
                      CFSTR("tailscale: defer control watchdog during iOS idle, control age => %.0fs"),
                      *(_QWORD *)&v4);
                    objc_release(v5);
                  }
                  self->_controlWatchdogDeferredForIdle = 1;
                }
              }
              else
              {
                if ( byte_100804E10 == 1 )
                {
                  v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
                  -[DLWLogger log:format:](
                    v6,
                    "log:format:",
                    1,
                    CFSTR("tailscale: control stream stale for %.0fs, reconnecting"),
                    *(_QWORD *)&v4);
                  objc_release(v6);
                }
                -[DLWTailscaleSocket closeControlPlaneAndScheduleReconnectWithReason:](
                  self,
                  "closeControlPlaneAndScheduleReconnectWithReason:",
                  CFSTR("control stream stale"));
              }
            }
          }
        }
      }
    }
  }
}
