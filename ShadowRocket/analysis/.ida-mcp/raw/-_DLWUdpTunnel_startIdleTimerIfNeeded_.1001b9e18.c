// -[DLWUdpTunnel startIdleTimerIfNeeded] @ 0x1001b9e18 size=0x1d4
void __cdecl -[DLWUdpTunnel startIdleTimerIfNeeded](DLWUdpTunnel *self, SEL a2)
{
  OS_dispatch_source *v3; // x0
  NSMutableDictionary *v4; // x20
  void *v5; // x21
  double v6; // d0
  int64_t v7; // x21
  uint64_t v8; // x20
  OS_dispatch_queue *v9; // x22
  dispatch_source_t v10; // x23
  OS_dispatch_source *v11; // x22
  dispatch_time_t v12; // x0
  OS_dispatch_source *v13; // x20
  OS_dispatch_source *v14; // x19
  void **v15; // [xsp+0h] [xbp-60h] BYREF
  __int64 v16; // [xsp+8h] [xbp-58h]
  __int64 (__fastcall *v17)(); // [xsp+10h] [xbp-50h]
  void *v18; // [xsp+18h] [xbp-48h]
  id v19; // [xsp+20h] [xbp-40h] BYREF
  id location; // [xsp+28h] [xbp-38h] BYREF

  v3 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel idleTimer](self, "idleTimer"));
  if ( v3 )
  {
    objc_release(v3);
  }
  else
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel sockets](self, "sockets"));
    v5 = -[NSMutableDictionary count](v4, "count");
    objc_release(v4);
    if ( v5 )
    {
      -[DLWUdpTunnel nextIdleTimerDelay](self, "nextIdleTimerDelay");
      v7 = (unsigned __int64)(v6 * 1000000000.0);
      if ( v7 )
        v8 = 1000000000;
      else
        v8 = 0;
      objc_initWeak(&location, self);
      v9 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
      v10 = dispatch_source_create((dispatch_source_type_t)&_dispatch_source_type_timer, 0, 0, (dispatch_queue_t)v9);
      -[DLWUdpTunnel setIdleTimer:](self, "setIdleTimer:", v10);
      objc_release(v10);
      objc_release(v9);
      v11 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel idleTimer](self, "idleTimer"));
      v12 = dispatch_time(0, v7);
      dispatch_source_set_timer((dispatch_source_t)v11, v12, 0xFFFFFFFFFFFFFFFFLL, v8);
      objc_release(v11);
      v13 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel idleTimer](self, "idleTimer"));
      v15 = _NSConcreteStackBlock;
      v16 = 3254779904LL;
      v17 = sub_1001BA010;
      v18 = &unk_100718478;
      objc_copyWeak(&v19, &location);
      dispatch_source_set_event_handler((dispatch_source_t)v13, &v15);
      objc_release(v13);
      v14 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel idleTimer](self, "idleTimer", v15, v16, v17, v18));
      dispatch_resume((dispatch_object_t)v14);
      objc_release(v14);
      objc_destroyWeak(&v19);
      objc_destroyWeak(&location);
    }
  }
}