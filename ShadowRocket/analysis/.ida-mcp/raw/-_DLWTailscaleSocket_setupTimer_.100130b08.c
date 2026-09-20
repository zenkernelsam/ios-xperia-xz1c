// -[DLWTailscaleSocket setupTimer] @ 0x100130b08
void __cdecl -[DLWTailscaleSocket setupTimer](DLWTailscaleSocket *self, SEL a2)
{
  DLWDispatchTimer *v3; // x20
  DLWDispatchTimer *v4; // x21
  OS_dispatch_queue *v5; // x20
  DLWDispatchTimer *v6; // x21
  double Current; // d0
  void **v8; // [xsp+0h] [xbp-50h] BYREF
  __int64 v9; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v10)(); // [xsp+10h] [xbp-40h]
  void *v11; // [xsp+18h] [xbp-38h]
  id v12; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket tickTimer](self, "tickTimer"));
  objc_release(v3);
  if ( !v3 )
  {
    objc_initWeak(&location, self);
    v4 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    v8 = _NSConcreteStackBlock;
    v9 = 3254779904LL;
    v10 = sub_100130C8C;
    v11 = &unk_100718478;
    objc_copyWeak(&v12, &location);
    v6 = -[DLWDispatchTimer initWithQueue:eventHandler:](v4, "initWithQueue:eventHandler:", v5, &v8);
    -[DLWTailscaleSocket setTickTimer:](self, "setTickTimer:", v6, v8, v9, v10, v11);
    objc_release(v6);
    objc_release(v5);
    self->_tickFastMode = 0;
    self->_tickTimerParked = 0;
    self->_tickWireGuardDeadlineMode = 0;
    self->_controlWatchdogDeferredForIdle = 0;
    self->_controlWatchdogActiveLogged = 0;
    Current = CFAbsoluteTimeGetCurrent();
    self->_lastTickActivityTime = Current;
    self->_demandIdleBaselineTime = Current;
    self->_lastDemandTunnelTrafficTime = 0.0;
    -[DLWTailscaleSocket updateTickTimerMode](self, "updateTickTimerMode");
    objc_destroyWeak(&v12);
    objc_destroyWeak(&location);
  }
}
