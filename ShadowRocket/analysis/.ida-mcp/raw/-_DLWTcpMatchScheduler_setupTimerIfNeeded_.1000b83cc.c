// -[DLWTcpMatchScheduler setupTimerIfNeeded] @ 0x1000b83cc
void __cdecl -[DLWTcpMatchScheduler setupTimerIfNeeded](DLWTcpMatchScheduler *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_queue *v4; // x20
  dispatch_source_t v5; // x21
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  OS_dispatch_source *v8; // x19
  void **v9; // [xsp+0h] [xbp-50h] BYREF
  __int64 v10; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v11)(); // [xsp+10h] [xbp-40h]
  void *v12; // [xsp+18h] [xbp-38h]
  id v13; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
  objc_release(v3);
  if ( !v3 )
  {
    objc_initWeak(&location, self);
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler queue](self, "queue"));
    v5 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v4);
    -[DLWTcpMatchScheduler setTimer:](self, "setTimer:", v5);
    objc_release(v5);
    objc_release(v4);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v6, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer"));
    v9 = _NSConcreteStackBlock;
    v10 = 3254779904LL;
    v11 = sub_1000B854C;
    v12 = &unk_100718478;
    objc_copyWeak(&v13, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v7, &v9);
    objc_release(v7);
    v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpMatchScheduler timer](self, "timer", v9, v10, v11, v12));
    dispatch_resume((dispatch_object_t)v8);
    objc_release(v8);
    objc_destroyWeak(&v13);
    objc_destroyWeak(&location);
  }
}
