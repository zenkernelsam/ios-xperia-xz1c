// -[DLWTailscaleSocket updateControlWatchdogTimer] @ 0x1001321a8
void __cdecl -[DLWTailscaleSocket updateControlWatchdogTimer](DLWTailscaleSocket *self, SEL a2)
{
  double lastControlActivityTime; // d9
  double v4; // d8
  DLWLogger *v5; // x20
  double v6; // d9
  double v7; // d8
  DLWLogger *v8; // x20
  DLWDispatchTimer *v9; // x20
  DLWDispatchTimer *v10; // x21
  OS_dispatch_queue *v11; // x20
  DLWDispatchTimer *v12; // x21
  double v13; // d9
  double v14; // d8
  double v15; // d0
  unsigned __int64 v16; // x20
  DLWLogger *v17; // x21
  DLWDispatchTimer *v18; // x19
  _QWORD v19[4]; // [xsp+10h] [xbp-70h] BYREF
  id v20; // [xsp+30h] [xbp-50h] BYREF
  id location; // [xsp+38h] [xbp-48h] BYREF

  if ( !self->_tc
    || !self->_sessionStarted
    || self->_sessionDealloc
    || !self->_controlConnection
    || !self->_controlHTTPUpgraded
    || self->_mapPhase != 2
    || self->_mapStream.stream_id < 1
    || self->_lastControlActivityTime <= 0.0 )
  {
LABEL_17:
    -[DLWTailscaleSocket stopControlWatchdogTimer](self, "stopControlWatchdogTimer");
    return;
  }
  if ( -[DLWTailscaleSocket shouldPauseControlWatchdogForDemandIdle](self, "shouldPauseControlWatchdogForDemandIdle") )
  {
    if ( !self->_controlWatchdogDeferredForIdle )
    {
      lastControlActivityTime = self->_lastControlActivityTime;
      v4 = 0.0;
      if ( lastControlActivityTime > 0.0 )
        v4 = fmax(CFAbsoluteTimeGetCurrent() - lastControlActivityTime, 0.0);
      if ( byte_100804E10 == 1 )
      {
        v5 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
        -[DLWLogger log:format:](
          v5,
          "log:format:",
          2,
          CFSTR("tailscale: pause control watchdog during iOS idle, control age => %.0fs"),
          *(_QWORD *)&v4);
        objc_release(v5);
      }
      self->_controlWatchdogDeferredForIdle = 1;
    }
    self->_controlWatchdogActiveLogged = 0;
    goto LABEL_17;
  }
  if ( self->_controlWatchdogDeferredForIdle )
  {
    v6 = self->_lastControlActivityTime;
    v7 = 0.0;
    if ( v6 > 0.0 )
      v7 = fmax(CFAbsoluteTimeGetCurrent() - v6, 0.0);
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        2,
        CFSTR("tailscale: resume control watchdog after iOS idle, control age => %.0fs"),
        *(_QWORD *)&v7);
      objc_release(v8);
    }
    self->_controlWatchdogDeferredForIdle = 0;
    self->_controlWatchdogActiveLogged = 0;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlWatchdogTimer](self, "controlWatchdogTimer"));
  objc_release(v9);
  if ( !v9 )
  {
    objc_initWeak(&location, self);
    v10 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    v19[0] = _NSConcreteStackBlock;
    v19[1] = 3254779904LL;
    v19[2] = sub_100132568;
    v19[3] = &unk_100718478;
    objc_copyWeak(&v20, &location);
    v12 = -[DLWDispatchTimer initWithQueue:eventHandler:](v10, "initWithQueue:eventHandler:", v11, v19);
    -[DLWTailscaleSocket setControlWatchdogTimer:](self, "setControlWatchdogTimer:", v12);
    objc_release(v12);
    objc_release(v11);
    objc_destroyWeak(&v20);
    objc_destroyWeak(&location);
  }
  v13 = self->_lastControlActivityTime;
  v14 = 0.0;
  if ( v13 > 0.0 )
    v14 = fmax(CFAbsoluteTimeGetCurrent() - v13, 0.0);
  v15 = 120.0 - v14;
  if ( 120.0 - v14 <= 0.0 )
    v16 = 1;
  else
    v16 = (unsigned __int64)((120.0 - v14) * 1000000000.0);
  if ( !self->_controlWatchdogActiveLogged )
  {
    if ( byte_100804E10 == 1 )
    {
      v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance", v15));
      -[DLWLogger log:format:](
        v17,
        "log:format:",
        2,
        CFSTR("tailscale: control watchdog active, next check in => %.0fs, control age => %.0fs"),
        (double)v16 / 1000000000.0,
        *(_QWORD *)&v14);
      objc_release(v17);
    }
    self->_controlWatchdogActiveLogged = 1;
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlWatchdogTimer](self, "controlWatchdogTimer", v15));
  -[DLWDispatchTimer startAfterAdaptive:](v18, "startAfterAdaptive:", v16);
  objc_release(v18);
}
