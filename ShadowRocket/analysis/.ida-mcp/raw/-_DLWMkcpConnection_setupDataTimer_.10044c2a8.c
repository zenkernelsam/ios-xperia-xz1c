// -[DLWMkcpConnection setupDataTimer] @ 0x10044c2a8
void __cdecl -[DLWMkcpConnection setupDataTimer](DLWMkcpConnection *self, SEL a2)
{
  DLWMkcpConfig *v3; // x21
  unsigned int v4; // w20
  OS_dispatch_queue *v5; // x21
  dispatch_source_t v6; // x22
  __int64 v7; // x20
  dispatch_time_t v8; // x21
  OS_dispatch_source *v9; // x22
  OS_dispatch_source *v10; // x20
  OS_dispatch_source *v11; // x19
  void **v12; // [xsp+0h] [xbp-50h] BYREF
  __int64 v13; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v14)(); // [xsp+10h] [xbp-40h]
  void *v15; // [xsp+18h] [xbp-38h]
  id v16; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection config](self, "config"));
  v4 = -[DLWMkcpConfig tti](v3, "tti");
  objc_release(v3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
  v6 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v5);
  -[DLWMkcpConnection setTimer:](self, "setTimer:", v6);
  v7 = 1000000LL * v4;
  objc_release(v6);
  objc_release(v5);
  v8 = dispatch_time(0, v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection timer](self, "timer"));
  dispatch_source_set_timer((dispatch_source_t)v9, v8, v7, 0);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection timer](self, "timer"));
  v12 = _NSConcreteStackBlock;
  v13 = 3254779904LL;
  v14 = sub_10044C454;
  v15 = &unk_100718478;
  objc_copyWeak(&v16, &location);
  dispatch_source_set_event_handler((dispatch_source_t)v10, &v12);
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection timer](self, "timer", v12, v13, v14, v15));
  dispatch_resume((dispatch_object_t)v11);
  objc_release(v11);
  objc_destroyWeak(&v16);
  objc_destroyWeak(&location);
}
