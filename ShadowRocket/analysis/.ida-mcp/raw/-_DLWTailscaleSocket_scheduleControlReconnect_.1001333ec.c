// -[DLWTailscaleSocket scheduleControlReconnect] @ 0x1001333ec
void __cdecl -[DLWTailscaleSocket scheduleControlReconnect](DLWTailscaleSocket *self, SEL a2)
{
  unsigned __int64 controlReconnectAttempts; // x9
  unsigned __int64 v4; // x11
  __int64 v5; // x22
  DLWDispatchTimer *v6; // x20
  DLWDispatchTimer *v7; // x21
  OS_dispatch_queue *v8; // x20
  DLWDispatchTimer *v9; // x21
  DLWDispatchTimer *v10; // x19
  void **v11; // [xsp+0h] [xbp-60h] BYREF
  __int64 v12; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v13)(); // [xsp+10h] [xbp-50h]
  void *v14; // [xsp+18h] [xbp-48h]
  id v15; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  if ( !self->_controlReconnectScheduled && self->_sessionStarted && !self->_sessionDealloc )
  {
    self->_controlReconnectScheduled = 1;
    controlReconnectAttempts = self->_controlReconnectAttempts;
    LOBYTE(v4) = 5;
    if ( controlReconnectAttempts < 5 )
      v4 = self->_controlReconnectAttempts;
    if ( (unsigned __int64)(1LL << v4) >= 0x1E )
      v5 = 30;
    else
      v5 = 1LL << v4;
    if ( controlReconnectAttempts <= 4 )
      self->_controlReconnectAttempts = controlReconnectAttempts + 1;
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlReconnectTimer](self, "controlReconnectTimer"));
    objc_release(v6);
    if ( !v6 )
    {
      objc_initWeak(&location, self);
      v7 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v11 = _NSConcreteStackBlock;
      v12 = 3254779904LL;
      v13 = sub_1001335B0;
      v14 = &unk_100718478;
      objc_copyWeak(&v15, &location);
      v9 = -[DLWDispatchTimer initWithQueue:eventHandler:](v7, "initWithQueue:eventHandler:", v8, &v11);
      -[DLWTailscaleSocket setControlReconnectTimer:](self, "setControlReconnectTimer:", v9, v11, v12, v13, v14);
      objc_release(v9);
      objc_release(v8);
      objc_destroyWeak(&v15);
      objc_destroyWeak(&location);
    }
    v10 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleSocket controlReconnectTimer](self, "controlReconnectTimer"));
    -[DLWDispatchTimer startAfterAdaptive:](v10, "startAfterAdaptive:", 1000000000 * v5);
    objc_release(v10);
  }
}
