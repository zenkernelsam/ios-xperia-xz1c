// -[DLWProxyTunnel scheduleRetryTimer] @ 0x1000b0c74 size=0x1c8
void __cdecl -[DLWProxyTunnel scheduleRetryTimer](DLWProxyTunnel *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_queue *v4; // x20
  dispatch_source_t v5; // x21
  OS_dispatch_source *v6; // x20
  OS_dispatch_source *v7; // x20
  double v8; // d8
  double v9; // d0
  double v10; // d0
  DLWLogger *v11; // x20
  OS_dispatch_source *v12; // x19
  dispatch_time_t v13; // x0
  _QWORD handler[5]; // [xsp+8h] [xbp-58h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel timer](self, "timer"));
  objc_release(v3);
  if ( !v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel queue](self, "queue"));
    v5 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v4);
    -[DLWProxyTunnel setTimer:](self, "setTimer:", v5);
    objc_release(v5);
    objc_release(v4);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel timer](self, "timer"));
    handler[0] = _NSConcreteStackBlock;
    handler[1] = 3254779904LL;
    handler[2] = sub_1000B0E3C;
    handler[3] = &unk_100718448;
    handler[4] = self;
    dispatch_source_set_event_handler((dispatch_source_t)v6, handler);
    objc_release(v6);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel timer](self, "timer"));
    dispatch_resume((dispatch_object_t)v7);
    objc_release(v7);
  }
  -[DLWProxyTunnel retryDelay](self, "retryDelay");
  v8 = 1.0;
  if ( v9 > 0.0 )
  {
    -[DLWProxyTunnel retryDelay](self, "retryDelay");
    v8 = v10;
  }
  if ( byte_100804E10 == 1 )
  {
    v11 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    -[DLWLogger log:format:](v11, "log:format:", 3, CFSTR("proxy tunnel retry bind after %.1fs"), *(_QWORD *)&v8);
    objc_release(v11);
  }
  v12 = objc_retainAutoreleasedReturnValue(-[DLWProxyTunnel timer](self, "timer"));
  v13 = dispatch_time(0, (unsigned __int64)(v8 * 1000000000.0));
  dispatch_source_set_timer(
    (dispatch_source_t)v12,
    v13,
    0xFFFFFFFFFFFFFFFFLL,
    (unsigned __int64)vcvtd_n_f64_u64((unsigned __int64)(v8 * 1000000000.0), 1u));
  objc_release(v12);
}