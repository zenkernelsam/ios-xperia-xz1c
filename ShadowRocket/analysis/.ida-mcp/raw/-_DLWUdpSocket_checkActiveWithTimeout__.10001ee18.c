// -[DLWUdpSocket checkActiveWithTimeout:] @ 0x10001ee18
void __cdecl -[DLWUdpSocket checkActiveWithTimeout:](DLWUdpSocket *self, SEL a2, double a3)
{
  double v5; // d1
  double v6; // d8
  OS_dispatch_source *v7; // x20
  OS_dispatch_source *v8; // x20
  OS_dispatch_queue *v9; // x20
  dispatch_source_t v10; // x21
  double v11; // d0
  dispatch_time_t v12; // x20
  OS_dispatch_source *v13; // x21
  OS_dispatch_source *v14; // x20
  OS_dispatch_source *v15; // x19
  void **v16; // [xsp+0h] [xbp-60h] BYREF
  __int64 v17; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v18)(); // [xsp+10h] [xbp-50h]
  void *v19; // [xsp+18h] [xbp-48h]
  id v20; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  objc_initWeak(&location, self);
  v5 = 3.0;
  if ( a3 >= 3.0 )
    v5 = a3;
  if ( a3 == 0.0 )
    v6 = 300.0;
  else
    v6 = v5;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer", 300.0, v5));
  objc_release(v7);
  if ( v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v8);
    objc_release(v8);
    -[DLWUdpSocket setTimer:](self, "setTimer:", 0);
  }
  -[DLWUdpSocket setTimeout:](self, "setTimeout:", v6);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
  v10 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v9);
  -[DLWUdpSocket setTimer:](self, "setTimer:", v10);
  objc_release(v10);
  objc_release(v9);
  -[DLWUdpSocket timeout](self, "timeout");
  v12 = dispatch_time(0, (__int64)(v11 * 1000000000.0));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
  dispatch_source_set_timer((dispatch_source_t)v13, v12, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
  objc_release(v13);
  v14 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer"));
  v16 = _NSConcreteStackBlock;
  v17 = 3254779904LL;
  v18 = sub_10001F028;
  v19 = &unk_100718478;
  objc_copyWeak(&v20, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v14, &v16);
  objc_release(v14);
  v15 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket timer](self, "timer", v16, v17, v18, v19));
  dispatch_resume((dispatch_object_t)v15);
  objc_release(v15);
  objc_destroyWeak(&v20);
  objc_destroyWeak(&location);
}
