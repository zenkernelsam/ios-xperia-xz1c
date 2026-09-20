// -[DLWMkcpConnection startConnectTimeout:] @ 0x10044c7e4
void __cdecl -[DLWMkcpConnection startConnectTimeout:](DLWMkcpConnection *self, SEL a2, double a3)
{
  OS_dispatch_queue *v5; // x20
  dispatch_source_t v6; // x21
  OS_dispatch_source *v7; // x20
  dispatch_time_t v8; // x20
  OS_dispatch_source *v9; // x21
  OS_dispatch_source *v10; // x19
  void **v11; // [xsp+0h] [xbp-60h] BYREF
  __int64 v12; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v13)(); // [xsp+10h] [xbp-50h]
  void *v14; // [xsp+18h] [xbp-48h]
  id v15; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  if ( a3 > 0.0 )
  {
    objc_initWeak(&location, self);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
    v6 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v5);
    -[DLWMkcpConnection setConnectTimer:](self, "setConnectTimer:", v6);
    objc_release(v6);
    objc_release(v5);
    v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer"));
    v11 = _NSConcreteStackBlock;
    v12 = 3254779904LL;
    v13 = sub_10044C97C;
    v14 = &unk_100718478;
    objc_copyWeak(&v15, &location);
    dispatch_source_set_event_handler((dispatch_source_t)v7, &v11);
    objc_release(v7);
    v8 = dispatch_time(0, (__int64)(a3 * 1000000000.0));
    v9 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer", v11, v12, v13, v14));
    dispatch_source_set_timer((dispatch_source_t)v9, v8, 0xFFFFFFFFFFFFFFFFLL, 0);
    objc_release(v9);
    v10 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection connectTimer](self, "connectTimer"));
    dispatch_resume((dispatch_object_t)v10);
    objc_release(v10);
    objc_destroyWeak(&v15);
    objc_destroyWeak(&location);
  }
}
