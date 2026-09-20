// -[DLWDNSQueryScheduler scheduleTimerAtTime:] @ 0x1000a2a64
void __cdecl -[DLWDNSQueryScheduler scheduleTimerAtTime:](DLWDNSQueryScheduler *self, SEL a2, double a3)
{
  OS_dispatch_source *v5; // x20
  OS_dispatch_queue *v6; // x20
  dispatch_source_t v7; // x21
  OS_dispatch_source *v8; // x20
  OS_dispatch_source *v9; // x20
  double v10; // d9
  OS_dispatch_source *v11; // x19
  dispatch_time_t v12; // x0
  void **v13; // [xsp+0h] [xbp-60h] BYREF
  __int64 v14; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v15)(); // [xsp+10h] [xbp-50h]
  void *v16; // [xsp+18h] [xbp-48h]
  id v17; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  if ( a3 <= 0.0 )
  {
    -[DLWDNSQueryScheduler cancelTimer](self, "cancelTimer");
  }
  else
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer"));
    objc_release(v5);
    if ( !v5 )
    {
      objc_initWeak(&location, self);
      v6 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler queue](self, "queue"));
      v7 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v6);
      -[DLWDNSQueryScheduler setTimer:](self, "setTimer:", v7);
      objc_release(v7);
      objc_release(v6);
      v8 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer"));
      v13 = _NSConcreteStackBlock;
      v14 = 3254779904LL;
      v15 = sub_1000A2C54;
      v16 = &unk_100718478;
      objc_copyWeak(&v17, &location);
      dispatch_source_set_event_handler((dispatch_source_t)v8, &v13);
      objc_release(v8);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer", v13, v14, v15, v16));
      dispatch_resume((dispatch_object_t)v9);
      objc_release(v9);
      objc_destroyWeak(&v17);
      objc_destroyWeak(&location);
    }
    v10 = fmax(a3 - CFAbsoluteTimeGetCurrent(), 0.0);
    -[DLWDNSQueryScheduler setScheduledFireTime:](self, "setScheduledFireTime:", a3);
    v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSQueryScheduler timer](self, "timer"));
    v12 = dispatch_time(0, (__int64)(v10 * 1000000000.0));
    dispatch_source_set_timer((dispatch_source_t)v11, v12, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
    objc_release(v11);
  }
}
