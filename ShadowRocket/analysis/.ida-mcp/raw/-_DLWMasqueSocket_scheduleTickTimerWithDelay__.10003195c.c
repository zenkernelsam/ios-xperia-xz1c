// -[DLWMasqueSocket scheduleTickTimerWithDelay:] @ 0x10003195c
void __cdecl -[DLWMasqueSocket scheduleTickTimerWithDelay:](DLWMasqueSocket *self, SEL a2, unsigned __int64 a3)
{
  unsigned __int64 v4; // x20
  DLWDispatchTimer *tickTimer; // x0
  DLWDispatchTimer *v6; // x22
  OS_dispatch_queue *v7; // x21
  DLWDispatchTimer *v8; // x0
  DLWDispatchTimer *v9; // x8
  void **v10; // [xsp+0h] [xbp-60h] BYREF
  __int64 v11; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v12)(); // [xsp+10h] [xbp-50h]
  void *v13; // [xsp+18h] [xbp-48h]
  id v14; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  if ( (~a3 & 0x7FFFFFFFFFFFFFFFLL) != 0 )
  {
    if ( a3 <= 0xF4240 )
      v4 = 1000000;
    else
      v4 = a3;
    tickTimer = self->_tickTimer;
    if ( !tickTimer )
    {
      objc_initWeak(&location, self);
      v6 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
      v7 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
      v10 = _NSConcreteStackBlock;
      v11 = 3254779904LL;
      v12 = sub_100031AAC;
      v13 = &unk_100718478;
      objc_copyWeak(&v14, &location);
      v8 = -[DLWDispatchTimer initWithQueue:eventHandler:](v6, "initWithQueue:eventHandler:", v7, &v10);
      v9 = self->_tickTimer;
      self->_tickTimer = v8;
      objc_release(v9);
      objc_release(v7);
      objc_destroyWeak(&v14);
      objc_destroyWeak(&location);
      tickTimer = self->_tickTimer;
    }
    -[DLWDispatchTimer startAfterAdaptive:](tickTimer, "startAfterAdaptive:", v4, v10, v11, v12, v13);
  }
  else
  {
    -[DLWMasqueSocket cancelTickTimer](self, "cancelTickTimer");
  }
}
