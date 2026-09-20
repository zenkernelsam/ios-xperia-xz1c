// -[DLWMieruSession scheduleUdpRetransmitTimerAtTime:allowLater:] @ 0x10009d6c4 size=0x188
void __cdecl -[DLWMieruSession scheduleUdpRetransmitTimerAtTime:allowLater:](
        DLWMieruSession *self,
        SEL a2,
        double a3,
        bool a4)
{
  double v6; // d0
  double v7; // d0
  DLWDispatchTimer *v8; // x20
  DLWDispatchTimer *v9; // x21
  OS_dispatch_queue *v10; // x20
  DLWDispatchTimer *v11; // x21
  double v12; // d0
  double v13; // d9
  DLWDispatchTimer *v14; // x19
  void **v15; // [xsp+0h] [xbp-60h] BYREF
  __int64 v16; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v17)(); // [xsp+10h] [xbp-50h]
  void *v18; // [xsp+18h] [xbp-48h]
  id v19; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  if ( a3 > 0.0 )
  {
    if ( a4
      || (-[DLWMieruSession udpRetransmitScheduledFireTime](self, "udpRetransmitScheduledFireTime"), v6 <= 0.0)
      || (-[DLWMieruSession udpRetransmitScheduledFireTime](self, "udpRetransmitScheduledFireTime"), v7 > a3) )
    {
      objc_initWeak(&location, self);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpRetransmitTimer](self, "udpRetransmitTimer"));
      objc_release(v8);
      if ( !v8 )
      {
        v9 = objc_alloc(&OBJC_CLASS___DLWDispatchTimer);
        v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
        v15 = _NSConcreteStackBlock;
        v16 = 3254779904LL;
        v17 = sub_10009D878;
        v18 = &unk_100718478;
        objc_copyWeak(&v19, &location);
        v11 = -[DLWDispatchTimer initWithQueue:eventHandler:](v9, "initWithQueue:eventHandler:", v10, &v15);
        -[DLWMieruSession setUdpRetransmitTimer:](self, "setUdpRetransmitTimer:", v11, v15, v16, v17, v18);
        objc_release(v11);
        objc_release(v10);
        objc_destroyWeak(&v19);
      }
      v12 = a3 - CFAbsoluteTimeGetCurrent();
      if ( v12 >= 0.0 )
        v13 = v12;
      else
        v13 = 0.0;
      -[DLWMieruSession setUdpRetransmitScheduledFireTime:](self, "setUdpRetransmitScheduledFireTime:", a3);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWMieruSession udpRetransmitTimer](self, "udpRetransmitTimer"));
      -[DLWDispatchTimer startAfter:interval:leeway:](
        v14,
        "startAfter:interval:leeway:",
        (unsigned __int64)(v13 * 1000000000.0),
        -1,
        50000000);
      objc_release(v14);
      objc_destroyWeak(&location);
    }
  }
}