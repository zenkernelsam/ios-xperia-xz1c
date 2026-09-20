// -[DLWTestStream startTimer] @ 0x100051ec4
void __cdecl -[DLWTestStream startTimer](DLWTestStream *self, SEL a2)
{
  double v3; // d0
  dispatch_time_t v4; // x20
  OS_dispatch_queue *v5; // x21
  dispatch_source_t v6; // x22
  OS_dispatch_source *v7; // x21
  DLWTestStream *v8; // x19
  NSObject *v9; // x20
  DLWTestStream *v10; // x19
  NSObject *v11; // x20
  _QWORD handler[4]; // [xsp+8h] [xbp-48h] BYREF
  id v13; // [xsp+28h] [xbp-28h]

  -[DLWTestStream timeout](self, "timeout");
  v4 = dispatch_time(0, (__int64)(v3 * 1000000000.0));
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  v6 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v5);
  -[DLWTestStream setTimer:](self, "setTimer:", v6);
  objc_release(v6);
  objc_release(v5);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWTestStream timer](self, "timer"));
  dispatch_source_set_timer((dispatch_source_t)v7, v4, 0xFFFFFFFFFFFFFFFFLL, 0x989680u);
  objc_release(v7);
  v8 = objc_retain(self);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWTestStream timer](v8, "timer"));
  handler[0] = _NSConcreteStackBlock;
  handler[1] = 3254779904LL;
  handler[2] = sub_100052028;
  handler[3] = &unk_100718448;
  v13 = v8;
  v10 = objc_retain(v8);
  dispatch_source_set_event_handler(v9, handler);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWTestStream timer](v10, "timer"));
  dispatch_activate(v11);
  objc_release(v11);
  objc_release(v13);
  objc_release(v10);
}
