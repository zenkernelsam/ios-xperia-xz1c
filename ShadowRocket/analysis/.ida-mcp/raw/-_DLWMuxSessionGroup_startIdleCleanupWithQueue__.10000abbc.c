// -[DLWMuxSessionGroup startIdleCleanupWithQueue:] @ 0x10000abbc size=0x15c
void __cdecl -[DLWMuxSessionGroup startIdleCleanupWithQueue:](DLWMuxSessionGroup *self, SEL a2, id a3)
{
  id v4; // x19
  DLWDispatchTimer *v5; // x21
  DLWDispatchTimer *v6; // x0
  DLWDispatchTimer *idleCleanupTimer; // x8
  DLWLogger *v8; // x21
  _QWORD v9[4]; // [xsp+10h] [xbp-50h] BYREF
  id v10; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  if ( !self->_idleCleanupTimer && self->_idleCheckInterval != 0.0 && self->_idleSessionTimeout != 0.0 )
  {
    objc_initWeak(&location, self);
    v5 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
    v9[0] = _NSConcreteStackBlock;
    v9[1] = 3254779904LL;
    v9[2] = sub_10000AD40;
    v9[3] = &unk_100718478;
    objc_copyWeak(&v10, &location);
    v6 = -[DLWDispatchTimer initWithQueue:eventHandler:](v5, "initWithQueue:eventHandler:", v4, v9);
    idleCleanupTimer = self->_idleCleanupTimer;
    self->_idleCleanupTimer = v6;
    objc_release(idleCleanupTimer);
    -[DLWDispatchTimer startAfter:interval:leeway:](
      self->_idleCleanupTimer,
      "startAfter:interval:leeway:",
      (unsigned __int64)(self->_idleCheckInterval * 1000000000.0),
      (unsigned __int64)(self->_idleCheckInterval * 1000000000.0),
      1000000000);
    if ( byte_100804E10 == 1 )
    {
      v8 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](
        v8,
        "log:format:",
        3,
        CFSTR("mux session group started idle cleanup timer (interval=%0.fs)"),
        *(_QWORD *)&self->_idleCheckInterval);
      objc_release(v8);
    }
    objc_destroyWeak(&v10);
    objc_destroyWeak(&location);
  }
  objc_release(v4);
}