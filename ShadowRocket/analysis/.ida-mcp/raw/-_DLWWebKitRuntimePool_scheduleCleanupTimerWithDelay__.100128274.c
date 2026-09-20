// -[DLWWebKitRuntimePool scheduleCleanupTimerWithDelay:] @ 0x100128274
void __cdecl -[DLWWebKitRuntimePool scheduleCleanupTimerWithDelay:](DLWWebKitRuntimePool *self, SEL a2, double a3)
{
  OS_dispatch_source *v5; // x20
  OS_dispatch_queue *v6; // x20
  dispatch_source_t v7; // x21
  double v8; // d0
  int64_t v9; // x20
  OS_dispatch_source *v10; // x21
  dispatch_time_t v11; // x0
  OS_dispatch_source *v12; // x20
  OS_dispatch_source *v13; // x19
  void **v14; // [xsp+0h] [xbp-60h] BYREF
  __int64 v15; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v16)(); // [xsp+10h] [xbp-50h]
  void *v17; // [xsp+18h] [xbp-48h]
  id v18; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  v5 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool cleanupTimer](self, "cleanupTimer"));
  objc_release(v5);
  if ( !v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool queue](self, "queue"));
    v7 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v6);
    -[DLWWebKitRuntimePool setCleanupTimer:](self, "setCleanupTimer:", v7);
    objc_release(v7);
    objc_release(v6);
    v8 = 1.0;
    if ( a3 >= 1.0 )
      v8 = a3;
    v9 = (unsigned __int64)(v8 * 1000000000.0);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool cleanupTimer](self, "cleanupTimer"));
    v11 = dispatch_time(0, v9);
    dispatch_source_set_timer((dispatch_source_t)v10, v11, 0xFFFFFFFFFFFFFFFFLL, 0x3B9ACA00u);
    objc_release(v10);
    objc_initWeak(&location, self);
    v12 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool cleanupTimer](self, "cleanupTimer"));
    v14 = _NSConcreteStackBlock;
    v15 = 3254779904LL;
    v16 = sub_100128430;
    v17 = &unk_100718478;
    objc_copyWeak(&v18, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v12, &v14);
    objc_release(v12);
    v13 = objc_retainAutoreleasedReturnValue(-[DLWWebKitRuntimePool cleanupTimer](self, "cleanupTimer", v14, v15, v16, v17));
    dispatch_resume((dispatch_object_t)v13);
    objc_release(v13);
    objc_destroyWeak(&v18);
    objc_destroyWeak(&location);
  }
}
