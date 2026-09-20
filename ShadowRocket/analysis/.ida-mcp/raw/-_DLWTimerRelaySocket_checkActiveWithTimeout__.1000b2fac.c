// -[DLWTimerRelaySocket checkActiveWithTimeout:] @ 0x1000b2fac
void __cdecl -[DLWTimerRelaySocket checkActiveWithTimeout:](DLWTimerRelaySocket *self, SEL a2, double a3)
{
  OS_dispatch_queue *v5; // x20
  dispatch_source_t v6; // x21
  double v7; // d0
  dispatch_time_t v8; // x20
  OS_dispatch_source *v9; // x21
  OS_dispatch_source *v10; // x20
  OS_dispatch_source *v11; // x19
  void **v12; // [xsp+0h] [xbp-60h] BYREF
  __int64 v13; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v14)(); // [xsp+10h] [xbp-50h]
  void *v15; // [xsp+18h] [xbp-48h]
  id v16; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  objc_initWeak(&location, self);
  -[DLWTimerRelaySocket cancelTimer](self, "cancelTimer");
  -[DLWTimerRelaySocket setTimeout:](self, "setTimeout:", a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWRelaySocket queue](self, "queue"));
  v6 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v5);
  -[DLWTimerRelaySocket setTimer:](self, "setTimer:", v6);
  objc_release(v6);
  objc_release(v5);
  -[DLWTimerRelaySocket timeout](self, "timeout");
  v8 = dispatch_time(0, (__int64)(v7 * 1000000000.0));
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTimerRelaySocket timer](self, "timer"));
  dispatch_source_set_timer((dispatch_source_t)v9, v8, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWTimerRelaySocket timer](self, "timer"));
  v12 = _NSConcreteStackBlock;
  v13 = 3254779904LL;
  v14 = sub_1000B3160;
  v15 = &unk_100718478;
  objc_copyWeak(&v16, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v10, &v12);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTimerRelaySocket timer](self, "timer", v12, v13, v14, v15));
  dispatch_resume((dispatch_object_t)v11);
  objc_release(v11);
  objc_destroyWeak(&v16);
  objc_destroyWeak(&location);
}
